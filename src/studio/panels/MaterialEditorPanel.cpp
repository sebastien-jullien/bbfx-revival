#include "MaterialEditorPanel.h"
#include "../assistant/Pointer.h"
#include "../../core/Language.h"
#include "PanelText.h"
#include "../ResourceEnumerator.h"
#include "../ShaderPreviewRenderer.h"
#include "../TextureThumbnailCache.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../commands/EditCommands.h"
#include "../render/Matter.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>
#include <imgui.h>

#include <optional>
#include <string_view>

namespace bbfx {

void MaterialEditorPanel::setMaterial(const std::string& materialName) { mMaterialName = materialName; }

void MaterialEditorPanel::render() {
    ImGui::Begin(trLabel("Material Editor"));
    renderPicker();
    if (!mMaterialName.empty()) {
        if (mRenderer && mRenderer->isInitialized()) ImGui::Image(mRenderer->getMaterialPreview(mMaterialName), {128, 128});
        renderLook();
    } else {
        ImGui::TextWrapped(tr("Choose a material above, or double-click one in the Asset Browser."));
    }
    renderCreation();
    ImGui::End();
}

void MaterialEditorPanel::renderPicker() {
    ImGui::SetNextItemWidth(-1);
    assistant::nameItem("##material", {mMaterialName.empty() ? "(choose a material)" : mMaterialName.c_str()});
    if (!ImGui::BeginCombo("##material", mMaterialName.empty() ? tr("(choose a material)") : mMaterialName.c_str(), ImGuiComboFlags_HeightLarge)) return;
    if (ImGui::IsWindowAppearing()) {
        mSearch[0] = 0;
        ImGui::SetKeyboardFocusHere();
    }
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##search", tr("Search..."), mSearch, sizeof(mSearch));
    for (const auto& name : ResourceEnumerator::listMaterials()) {
        if (!containsText(name, mSearch)) continue;
        const bool chosen = name == mMaterialName;
        if (ImGui::Selectable(name.c_str(), chosen)) setMaterial(name);
        if (chosen && ImGui::IsWindowAppearing()) ImGui::SetScrollHereY();
    }
    ImGui::EndCombo();
}

void MaterialEditorPanel::renderLook() {
    auto look = MaterialEdits::read(mMaterialName);
    if (!look) {
        ImGui::TextDisabled(tr("This material no longer exists."));
        return;
    }
    mShown = *look;
    if (look->physical) renderPhysical(*look);
    else {
        renderClassic(*look);
        renderTextures();
    }
}

void MaterialEditorPanel::follow(const MaterialLook& look, bool changed) {
    if (ImGui::IsItemActivated()) mBefore = mShown;
    if (changed) MaterialEdits::instance().apply(mMaterialName, look);
    if (!ImGui::IsItemDeactivatedAfterEdit() || look == mBefore) return;
    const auto set = [name = mMaterialName](const MaterialLook& wanted) {
        return [name, wanted] { MaterialEdits::instance().apply(name, wanted); };
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Edit material {}", mMaterialName), set(look), set(mBefore)));
}

void MaterialEditorPanel::renderClassic(MaterialLook& look) {
    ImGui::SeparatorText(tr("Colors"));
    follow(look, ImGui::ColorEdit3(trLabel("Diffuse"), look.diffuse.ptr()));
    follow(look, ImGui::ColorEdit3(trLabel("Specular"), look.specular.ptr()));
    follow(look, ImGui::ColorEdit3(trLabel("Ambient"), look.ambient.ptr()));
    follow(look, ImGui::ColorEdit3(trLabel("Emissive"), look.emissive.ptr()));
    follow(look, ImGui::SliderFloat(trLabel("Shininess"), &look.shininess, 0.0f, 128.0f));
    follow(look, ImGui::SliderFloat(trLabel("Alpha"), &look.diffuse.a, 0.0f, 1.0f));
}

void MaterialEditorPanel::renderPhysical(MaterialLook& look) {
    auto& own = *look.physical;
    if (mRenderer) ImGui::SameLine();
    ImGui::TextWrapped(tr("Physical material: its light and reflections come from the scene. It shows in high dynamic range projects."));
    const auto once = [&](const std::string& what, MaterialLook wanted) {      // un choix : appliqué et annulable d'un coup
        const auto set = [name = mMaterialName](MaterialLook to) { return [name, to = std::move(to)] { MaterialEdits::instance().apply(name, to); }; };
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("{} of {}", what, mMaterialName), set(std::move(wanted)), set(mShown)));
    };
    ImGui::SeparatorText(tr("Surface"));
    follow(look, ImGui::ColorEdit3(trLabel("Color"), look.diffuse.ptr()));
    const auto& settings = matter::settings();
    for (std::size_t i = 0; i < settings.size(); ++i) {
        const auto& setting = settings[i];
        if (std::string_view(setting.name) == "glow") {
            follow(look, ImGui::SliderFloat(trLabel(setting.label), &own.values[i], setting.low, setting.high));
            follow(look, ImGui::ColorEdit3(trLabel("Glow color"), look.emissive.ptr()));
            continue;
        }
        follow(look, ImGui::SliderFloat(trLabel(setting.label), &own.values[i], setting.low, setting.high));
        ImGui::SetItemTooltip("%s", tr(setting.tip));
    }
    ImGui::SeparatorText(tr("Pattern"));
    const auto& patterns = matter::patterns();
    if (ImGui::BeginCombo(trLabel("Pattern"), tr(patterns[static_cast<std::size_t>(own.pattern) % patterns.size()]))) {
        for (std::size_t i = 0; i < patterns.size(); ++i)
            if (ImGui::Selectable(trLabel(patterns[i]), own.pattern == static_cast<int>(i))) {
                auto wanted = look;
                wanted.physical->pattern = static_cast<int>(i);
                once(tr("Pattern"), std::move(wanted));
            }
        ImGui::EndCombo();
    }
    follow(look, ImGui::ColorEdit3(trLabel("Second color"), own.second.ptr()));
    follow(look, ImGui::SliderFloat(trLabel("Second color strength"), &own.second.a, 0.0f, 1.0f));
    ImGui::SeparatorText(tr("Pictures"));
    for (std::size_t i = 0; i < own.pictures.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        renderPicture(look, i);
        ImGui::PopID();
    }
}

void MaterialEditorPanel::renderPicture(MaterialLook& look, std::size_t index) {
    const auto& picture = matter::pictures()[index];
    const std::string current = look.physical->pictures[index];
    std::optional<std::string> chosen;
    if (mThumbCache && !current.empty()) {
        ImGui::Image(mThumbCache->getThumbnail(current), {24, 24});
        ImGui::SameLine();
    }
    if (ImGui::Button(((current.empty() ? std::string(tr("(none)")) : current) + "###pick").c_str(), {200, 0})) {
        mSearch[0] = 0;
        ImGui::OpenPopup("pictures");
    }
    ImGui::SameLine();
    ImGui::TextUnformatted(tr(picture.label));
    if (!current.empty()) {
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Remove"))) chosen = "";
    }
    if (ImGui::BeginPopup("pictures")) {
        ImGui::SetNextItemWidth(300);
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::InputTextWithHint("##search", tr("Search..."), mSearch, sizeof(mSearch));
        std::vector<std::string> shown;
        for (const auto& name : ResourceEnumerator::listTextures()) if (containsText(name, mSearch)) shown.push_back(name);
        if (ImGui::BeginChild("list", {300, 260})) {
            ImGuiListClipper lines;
            lines.Begin(static_cast<int>(shown.size()), 28.0f);
            while (lines.Step())
                for (int i = lines.DisplayStart; i < lines.DisplayEnd; ++i) {
                    if (mThumbCache) {
                        ImGui::Image(mThumbCache->getThumbnail(shown[i]), {24, 24});
                        ImGui::SameLine();
                    }
                    if (ImGui::Selectable(shown[i].c_str(), shown[i] == current, 0, {0, 24})) chosen = shown[i];
                }
        }
        ImGui::EndChild();
        if (chosen) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (!chosen) return;
    auto wanted = look;
    wanted.physical->pictures[index] = *chosen;
    const auto set = [name = mMaterialName](MaterialLook to) { return [name, to = std::move(to)] { MaterialEdits::instance().apply(name, to); }; };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Picture of {}", mMaterialName), set(std::move(wanted)), set(mShown)));
}

void MaterialEditorPanel::renderTextures() {
    ImGui::SeparatorText(tr("Textures"));
    const auto material = Ogre::MaterialManager::getSingleton().getByName(mMaterialName, Ogre::RGN_AUTODETECT);
    if (!material || material->getNumTechniques() == 0 || material->getTechnique(0)->getNumPasses() == 0) return;
    const auto& layers = material->getTechnique(0)->getPass(0)->getTextureUnitStates();
    if (layers.empty()) ImGui::TextDisabled(tr("No texture"));
    for (std::size_t i = 0; i < layers.size(); ++i) {
        const std::string& texture = layers[i]->getTextureName();
        if (mThumbCache && !texture.empty()) {
            ImGui::Image(mThumbCache->getThumbnail(texture), {48, 48});
            ImGui::SameLine();
        }
        ImGui::Text(tr("Slot %d: %s"), static_cast<int>(i), texture.empty() ? tr("(none)") : texture.c_str());
    }
}

void MaterialEditorPanel::renderCreation() {
    ImGui::SeparatorText(tr("New material"));
    ImGui::SetNextItemWidth(200);
    const bool enter = ImGui::InputTextWithHint("##newmat", tr("Name"), mNewName, sizeof(mNewName), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
    assistant::nameItem("##start", {"Physical", "Classic", "Copy of this one"});
    ImGui::Combo("##start", &mStart, (std::string(tr("Physical")) + '\0' + tr("Classic") + '\0' + tr("Copy of this one") + '\0').c_str());
    ImGui::SetItemTooltip(tr("What it starts from. The scene lights a physical material; a classic one suits projects from before 3.6."));
    ImGui::SameLine();
    const bool nothingToCopy = mStart == 2 && mMaterialName.empty();
    ImGui::BeginDisabled(nothingToCopy);
    const bool asked = ImGui::Button(trLabel("Create"));
    ImGui::EndDisabled();
    if (nothingToCopy || (!asked && !enter)) return;
    const std::string name = mNewName, from = mStart == 0 ? std::string(MaterialEdits::kPhysical) : mStart == 1 ? std::string() : mMaterialName;
    if (!name.empty() && !Ogre::MaterialManager::getSingleton().resourceExists(name, Ogre::RGN_AUTODETECT)) {
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Create the material {}", name),
            [this, name, from] { if (MaterialEdits::instance().create(name, from)) setMaterial(name); },
            [this, name, before = mMaterialName] {
                MaterialEdits::instance().remove(name);
                if (mRenderer) mRenderer->invalidate();     // son aperçu ne servira pas à une autre du même nom
                setMaterial(before);
            }));
        mNewName[0] = 0;
    } else {
        ToastSystem::instance().toast(name.empty() ? tr("Type a name first") : trWith("This name is already used: {}", name), ToastSeverity::Warning);
    }
}

} // namespace bbfx
