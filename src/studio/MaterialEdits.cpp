#include "MaterialEdits.h"
#include "../core/Language.h"
#include "ResourceEnumerator.h"
#include "render/Matter.h"
#include "../core/LiveMaterial.h"
#include <OgreMaterialManager.h>
#include <algorithm>
#include <cmath>
#include <array>
#include <stdexcept>

namespace bbfx {

namespace {

Ogre::MaterialPtr findMaterial(const std::string& name) {
    if (name.empty()) return nullptr;
    auto material = Ogre::MaterialManager::getSingleton().getByName(name, Ogre::RGN_AUTODETECT);
    if (material) material->load();
    return material;
}

nlohmann::json colourToJson(const Ogre::ColourValue& c) { return {c.r, c.g, c.b, c.a}; }

Ogre::ColourValue colourFrom(const nlohmann::json& saved, const char* key, const Ogre::ColourValue& otherwise) {
    const auto it = saved.find(key);
    if (it == saved.end()) return otherwise;
    const auto c = it->get<std::array<float, 4>>();
    return Ogre::ColourValue(c[0], c[1], c[2], c[3]);
}

} // namespace

MaterialEdits& MaterialEdits::instance() {
    static MaterialEdits inst;
    return inst;
}

std::optional<MaterialLook> MaterialEdits::read(const std::string& name) {
    const auto material = findMaterial(name);
    if (!material || material->getNumTechniques() == 0 || material->getTechnique(0)->getNumPasses() == 0) return std::nullopt;
    const auto& pass = *material->getTechnique(0)->getPass(0);
    MaterialLook look{pass.getDiffuse(), pass.getSpecular(), pass.getAmbient(), pass.getSelfIllumination(), pass.getShininess(), {}};
    if (matter::is(*material)) {
        const auto colour = [&](const char* constant, bool strength) {
            const auto v = matter::get(*material, constant);
            return Ogre::ColourValue(v.x, v.y, v.z, strength ? v.w : 1.0f);
        };
        look.diffuse = colour("color", false);
        look.emissive = colour("glow", false);
        auto& own = look.physical.emplace();
        for (const auto& setting : matter::settings()) own.values.push_back(matter::read(*material, setting));
        own.second = colour("second", true);
        own.pattern = static_cast<int>(std::lround(matter::get(*material, "matter").x));
        for (const auto& picture : matter::pictures()) own.pictures.push_back(matter::picture(*material, picture.unit));
    }
    return look;
}

/// Pose sur une matière physique ce qu'elle a de plus.
static void writePhysical(Ogre::Material& material, const MaterialLook& look) {
    const auto& own = *look.physical;
    const auto colour = [&](const char* constant, const Ogre::ColourValue& c, float w) { matter::set(material, constant, {c.r, c.g, c.b, w}); };
    colour("color", look.diffuse, matter::get(material, "color").w);
    colour("glow", look.emissive, matter::get(material, "glow").w);
    colour("second", own.second, own.second.a);
    matter::set(material, "matter", Ogre::Vector4(static_cast<float>(own.pattern)));
    const auto& settings = matter::settings();
    for (std::size_t i = 0; i < settings.size(); ++i) matter::write(material, settings[i], own.values[i]);
    const auto& pictures = matter::pictures();
    for (std::size_t i = 0; i < pictures.size(); ++i)
        if (own.pictures[i] != matter::picture(material, pictures[i].unit)) matter::setPicture(material, pictures[i].unit, own.pictures[i]);
    ++matter::revision();
}

void MaterialEdits::apply(const std::string& name, const MaterialLook& look) {
    const auto before = read(name);
    if (!before || *before == look) return;
    mDelivered.emplace(name, *before);
    bool rebuild = false;
    const auto material = findMaterial(name);
    if (look.physical && before->physical) return writePhysical(*material, look);
    onEveryPass(*material, [&](Ogre::Pass& pass) {
        const bool shone = shines(pass);
        pass.setDiffuse(look.diffuse);
        pass.setSpecular(look.specular);
        pass.setAmbient(look.ambient);
        pass.setSelfIllumination(look.emissive);
        pass.setShininess(look.shininess);
        rebuild |= shone != shines(pass);
    });
    if (rebuild) rebuildShader(*material);
}

const MaterialEdits::Created* MaterialEdits::findCreated(const std::string& name) const {
    const auto it = std::find_if(mCreated.begin(), mCreated.end(), [&](const Created& one) { return one.name == name; });
    return it == mCreated.end() ? nullptr : &*it;
}

bool MaterialEdits::create(const std::string& name, const std::string& from) {
    auto& materials = Ogre::MaterialManager::getSingleton();
    if (name.empty() || materials.resourceExists(name, Ogre::RGN_AUTODETECT)) return false;
    if (const auto source = findMaterial(from)) {
        copyMaterial(source, name);
        // La copie d'une copie part de la matière livrée : c'est elle qu'un projet rouvert retrouvera.
        const auto* parent = findCreated(from);
        mCreated.push_back({name, parent ? parent->from : from});
    } else {
        materials.create(name, Ogre::RGN_DEFAULT)->load();
        mCreated.push_back({name, {}});
    }
    ResourceEnumerator::invalidateCache();
    return true;
}

void MaterialEdits::remove(const std::string& name) {
    if (!std::erase_if(mCreated, [&](const Created& one) { return one.name == name; })) return;
    mDelivered.erase(name);
    Ogre::MaterialManager::getSingleton().remove(name, Ogre::RGN_DEFAULT);
    ResourceEnumerator::invalidateCache();
}

bool MaterialEdits::restore() {
    for (const auto& [name, look] : std::map(mDelivered))
        if (!findCreated(name)) apply(name, look);
    for (const auto& one : mCreated) Ogre::MaterialManager::getSingleton().remove(one.name, Ogre::RGN_DEFAULT);
    const bool removed = !mCreated.empty();
    if (removed) ResourceEnumerator::invalidateCache();
    mDelivered.clear();
    mCreated.clear();
    mWaiting.clear();
    return removed;
}

nlohmann::json MaterialEdits::toJson() const {
    auto saved = nlohmann::json::array();
    const auto add = [&](const std::string& name, const Created* created) {
        const auto look = read(name);
        if (!look) return;
        nlohmann::json one = {{"name", name}, {"created", created != nullptr},
                              {"diffuse", colourToJson(look->diffuse)}, {"emissive", colourToJson(look->emissive)}};
        if (created && !created->from.empty()) one["from"] = created->from;
        if (look->physical) {
            const auto& own = *look->physical;
            auto& kept = one["physical"] = {{"second", colourToJson(own.second)}, {"pattern", own.pattern}};
            for (std::size_t i = 0; i < own.values.size(); ++i) kept[matter::settings()[i].name] = own.values[i];
            for (std::size_t i = 0; i < own.pictures.size(); ++i) kept[matter::pictures()[i].name] = own.pictures[i];
        } else {
            one["specular"] = colourToJson(look->specular);
            one["ambient"] = colourToJson(look->ambient);
            one["shininess"] = look->shininess;
        }
        saved.push_back(std::move(one));
    };
    for (const auto& one : mCreated) add(one.name, &one);
    for (const auto& [name, delivered] : mDelivered)
        if (!findCreated(name) && read(name) != delivered) add(name, nullptr);
    for (const auto& one : mWaiting)
        if (std::none_of(saved.begin(), saved.end(), [&](const auto& s) { return s["name"] == one.value("name", ""); })) saved.push_back(one);
    return saved;
}

std::vector<std::string> MaterialEdits::fromJson(const nlohmann::json& saved) {
    std::vector<std::string> problems;
    for (const auto& entry : saved)
        try {
            place(entry);
        } catch (const std::exception& e) {
            problems.push_back(e.what());
            if (entry.is_object()) mWaiting.push_back(entry);      // gardée telle quelle : son plugin peut revenir
        }
    return problems;
}

void MaterialEdits::place(const nlohmann::json& entry) {
    const auto name = entry.at("name").get<std::string>();
    if (entry.value("created", false)) {
        const auto from = entry.value("from", "");
        create(name, from.empty() || findMaterial(from) || !entry.contains("physical") ? from : kPhysical);
    }
    auto look = read(name);
    if (!look) throw std::runtime_error(trWith("material not found: {}", name));
    look->diffuse = colourFrom(entry, "diffuse", look->diffuse);
    look->specular = colourFrom(entry, "specular", look->specular);
    look->ambient = colourFrom(entry, "ambient", look->ambient);
    look->emissive = colourFrom(entry, "emissive", look->emissive);
    look->shininess = entry.value("shininess", look->shininess);
    if (const auto kept = entry.find("physical"); kept != entry.end() && look->physical) {
        auto& own = *look->physical;
        own.second = colourFrom(*kept, "second", own.second);
        own.pattern = std::clamp(kept->value("pattern", own.pattern), 0, static_cast<int>(matter::patterns().size()) - 1);
        for (std::size_t i = 0; i < own.values.size(); ++i) own.values[i] = kept->value(matter::settings()[i].name, own.values[i]);
        for (std::size_t i = 0; i < own.pictures.size(); ++i) own.pictures[i] = kept->value(matter::pictures()[i].name, own.pictures[i]);
    }
    apply(name, *look);
}

} // namespace bbfx
