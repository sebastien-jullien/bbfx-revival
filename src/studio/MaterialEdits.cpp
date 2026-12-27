#include "MaterialEdits.h"
#include "ResourceEnumerator.h"
#include "../core/LiveMaterial.h"
#include <OgreMaterialManager.h>
#include <array>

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
    return MaterialLook{pass.getDiffuse(), pass.getSpecular(), pass.getAmbient(), pass.getSelfIllumination(), pass.getShininess()};
}

void MaterialEdits::apply(const std::string& name, const MaterialLook& look) {
    const auto before = read(name);
    if (!before || *before == look) return;
    mDelivered.emplace(name, *before);
    bool rebuild = false;
    const auto material = findMaterial(name);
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

bool MaterialEdits::create(const std::string& name) {
    auto& materials = Ogre::MaterialManager::getSingleton();
    if (name.empty() || materials.resourceExists(name, Ogre::RGN_AUTODETECT)) return false;
    materials.create(name, Ogre::RGN_DEFAULT)->load();
    mCreated.insert(name);
    ResourceEnumerator::invalidateCache();
    return true;
}

bool MaterialEdits::restore() {
    for (const auto& [name, look] : std::map(mDelivered))
        if (!mCreated.count(name)) apply(name, look);
    for (const auto& name : mCreated) Ogre::MaterialManager::getSingleton().remove(name, Ogre::RGN_DEFAULT);
    const bool removed = !mCreated.empty();
    if (removed) ResourceEnumerator::invalidateCache();
    mDelivered.clear();
    mCreated.clear();
    return removed;
}

nlohmann::json MaterialEdits::toJson() const {
    auto saved = nlohmann::json::array();
    const auto add = [&](const std::string& name, bool created) {
        const auto look = read(name);
        if (!look) return;
        saved.push_back({{"name", name}, {"created", created},
                         {"diffuse", colourToJson(look->diffuse)}, {"specular", colourToJson(look->specular)},
                         {"ambient", colourToJson(look->ambient)}, {"emissive", colourToJson(look->emissive)},
                         {"shininess", look->shininess}});
    };
    for (const auto& name : mCreated) add(name, true);
    for (const auto& [name, delivered] : mDelivered)
        if (!mCreated.count(name) && read(name) != delivered) add(name, false);
    return saved;
}

void MaterialEdits::fromJson(const nlohmann::json& saved) {
    for (const auto& entry : saved) {
        const auto name = entry.at("name").get<std::string>();
        if (entry.value("created", false)) create(name);
        auto look = read(name);
        if (!look) throw std::runtime_error("material not found: " + name);
        look->diffuse = colourFrom(entry, "diffuse", look->diffuse);
        look->specular = colourFrom(entry, "specular", look->specular);
        look->ambient = colourFrom(entry, "ambient", look->ambient);
        look->emissive = colourFrom(entry, "emissive", look->emissive);
        look->shininess = entry.value("shininess", look->shininess);
        apply(name, *look);
    }
}

} // namespace bbfx
