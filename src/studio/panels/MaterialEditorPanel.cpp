#include "MaterialEditorPanel.h"
#include "PanelText.h"
#include "../ResourceEnumerator.h"
#include "../ShaderPreviewRenderer.h"
#include "../TextureThumbnailCache.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../commands/EditCommands.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>
#include <imgui.h>

namespace bbfx {

void MaterialEditorPanel::setMaterial(const std::string& materialName) { mMaterialName = materialName; }

void MaterialEditorPanel::render() {
    ImGui::Begin("Material Editor");
    renderPicker();
    if (!mMaterialName.empty()) {
        if (mRenderer && mRenderer->isInitialized()) ImGui::Image(mRenderer->getMaterialPreview(mMaterialName), {128, 128});
        renderColours();
        renderTextures();
    } else {
        ImGui::TextWrapped("Choose a material above, or double-click one in the Asset Browser.");
    }
    renderCreation();
    ImGui::End();
}

void MaterialEditorPanel::renderPicker() {
    ImGui::SetNextItemWidth(-1);
    if (!ImGui::BeginCombo("##material", mMaterialName.empty() ? "(choose a material)" : mMaterialName.c_str(), ImGuiComboFlags_HeightLarge)) return;
    if (ImGui::IsWindowAppearing()) {
        mSearch[0] = 0;
        ImGui::SetKeyboardFocusHere();
    }
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##search", "Search...", mSearch, sizeof(mSearch));
    for (const auto& name : ResourceEnumerator::listMaterials()) {
        if (!containsText(name, mSearch)) continue;
        const bool chosen = name == mMaterialName;
        if (ImGui::Selectable(name.c_str(), chosen)) setMaterial(name);
        if (chosen && ImGui::IsWindowAppearing()) ImGui::SetScrollHereY();
    }
    ImGui::EndCombo();
}

void MaterialEditorPanel::renderColours() {
    auto look = MaterialEdits::read(mMaterialName);
    if (!look) {
        ImGui::TextDisabled("This material no longer exists.");
        return;
    }
    const MaterialLook before = *look;
    ImGui::SeparatorText("Colors");
    const auto follow = [&](bool changed) {
        if (ImGui::IsItemActivated()) mBefore = before;
        if (changed) MaterialEdits::instance().apply(mMaterialName, *look);
        if (!ImGui::IsItemDeactivatedAfterEdit() || *look == mBefore) return;
        const auto set = [name = mMaterialName](const MaterialLook& wanted) {
            return [name, wanted] { MaterialEdits::instance().apply(name, wanted); };
        };
        CommandManager::instance().execute(std::make_unique<LambdaCommand>("Edit material " + mMaterialName, set(*look), set(mBefore)));
    };
    follow(ImGui::ColorEdit3("Diffuse", look->diffuse.ptr()));
    follow(ImGui::ColorEdit3("Specular", look->specular.ptr()));
    follow(ImGui::ColorEdit3("Ambient", look->ambient.ptr()));
    follow(ImGui::ColorEdit3("Emissive", look->emissive.ptr()));
    follow(ImGui::SliderFloat("Shininess", &look->shininess, 0.0f, 128.0f));
    follow(ImGui::SliderFloat("Alpha", &look->diffuse.a, 0.0f, 1.0f));
}

void MaterialEditorPanel::renderTextures() {
    ImGui::SeparatorText("Textures");
    const auto material = Ogre::MaterialManager::getSingleton().getByName(mMaterialName, Ogre::RGN_AUTODETECT);
    if (!material || material->getNumTechniques() == 0 || material->getTechnique(0)->getNumPasses() == 0) return;
    const auto& layers = material->getTechnique(0)->getPass(0)->getTextureUnitStates();
    if (layers.empty()) ImGui::TextDisabled("No texture");
    for (std::size_t i = 0; i < layers.size(); ++i) {
        const std::string& texture = layers[i]->getTextureName();
        if (mThumbCache && !texture.empty()) {
            ImGui::Image(mThumbCache->getThumbnail(texture), {48, 48});
            ImGui::SameLine();
        }
        ImGui::Text("Slot %d: %s", static_cast<int>(i), texture.empty() ? "(none)" : texture.c_str());
    }
}

void MaterialEditorPanel::renderCreation() {
    ImGui::SeparatorText("New material");
    ImGui::SetNextItemWidth(200);
    const bool enter = ImGui::InputTextWithHint("##newmat", "Name", mNewName, sizeof(mNewName), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if (!ImGui::Button("Create") && !enter) return;
    const std::string name = mNewName;
    if (MaterialEdits::instance().create(name)) {
        setMaterial(name);
        mNewName[0] = 0;
    } else {
        ToastSystem::instance().toast(name.empty() ? "Type a name first" : "This name is already used: " + name, ToastSeverity::Warning);
    }
}

} // namespace bbfx
