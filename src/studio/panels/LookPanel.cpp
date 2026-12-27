#include "LookPanel.h"

#include "../StudioEngine.h"
#include "../commands/CommandManager.h"

#include <OgreResourceGroupManager.h>
#include <imgui.h>
#include <imgui_stdlib.h>

#include <memory>

namespace bbfx {

void LookPanel::record(StudioEngine& engine, const char* title, bool hdr, const Look& look) {
    const auto put = [&engine](bool on, Look values) {
        return [&engine, on, values = std::move(values)] { engine.setHdr(on); engine.getLook() = values; };
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(title, put(engine.isHdr(), engine.getLook()), put(hdr, look)));
}

void LookPanel::change(StudioEngine& engine, const char* title, const std::function<void(StudioEngine&)>& edit) {
    const bool hdr = engine.isHdr();
    const Look look = engine.getLook();
    edit(engine);
    record(engine, title, hdr, look);
}

void LookPanel::render(StudioEngine& engine) {
    if (!ImGui::Begin("Look")) { ImGui::End(); return; }

    int pipeline = engine.isHdr() ? 1 : 0;
    ImGui::SetNextItemWidth(-90.0f);
    if (ImGui::Combo("Image", &pipeline, "Classic (3.5)\0High dynamic range\0"))
        change(engine, "Choose the image", [&](StudioEngine& e) { e.setHdr(pipeline == 1); });
    if (!engine.isHdr()) {
        ImGui::TextWrapped("The classic image of BBFx 3.5. Switch to high dynamic range for real light: glow, film curve, moods, soft shadows and haze.");
        ImGui::End();
        return;
    }

    auto& look = engine.getLook();
    ImGui::SetNextItemWidth(-90.0f);
    if (ImGui::BeginCombo("Mood", moodAt(look.get("mood")).label)) {
        for (int i = 0; i < static_cast<int>(moods().size()); ++i)
            if (ImGui::Selectable(moods()[i].label, i == static_cast<int>(look.get("mood"))))
                change(engine, "Choose the mood", [i](StudioEngine& e) { e.getLook().values["mood"] = static_cast<float>(i); });
        ImGui::EndCombo();
    }

    static const std::map<std::string, const char*> titles = {{"exposure", "Light"}, {"mood_amount", "Colors"}, {"antialias", "Finish"}};
    for (const auto& setting : lookSettings()) {
        if (std::string(setting.name) == "mood") continue;
        if (const auto title = titles.find(setting.name); title != titles.end()) ImGui::SeparatorText(title->second);
        float value = look.get(setting.name);
        const Look before = look;
        ImGui::SetNextItemWidth(-110.0f);
        if (ImGui::SliderFloat(setting.label, &value, setting.low, setting.high, "%.2f")) look.values[setting.name] = value;
        if (ImGui::IsItemActivated()) mBefore = before;
        if (ImGui::IsItemDeactivatedAfterEdit()) record(engine, "Adjust the look", true, mBefore);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\nRight click: back to %.2f", setting.tip, setting.start);
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
            change(engine, "Reset a setting", [&](StudioEngine& e) { e.getLook().values.erase(setting.name); });
        if (std::string(setting.name) != "table_amount") continue;

        if (!mTyping) mTable = look.table;
        ImGui::SetNextItemWidth(-110.0f);
        const bool done = ImGui::InputTextWithHint("Color table", "file.cube or strip.png", &mTable, ImGuiInputTextFlags_EnterReturnsTrue);
        mTyping = ImGui::IsItemActive();
        if (done || ImGui::IsItemDeactivatedAfterEdit()) {
            if (!mTable.empty() && !Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(mTable))
                ImGui::OpenPopup("NoTable");
            else if (mTable != look.table)
                change(engine, "Choose a color table", [&](StudioEngine& e) { e.getLook().table = mTable; });
        }
        if (ImGui::BeginPopup("NoTable")) { ImGui::TextUnformatted("This file is not in the project's folders"); ImGui::EndPopup(); }
    }
    if (ImGui::Button("Reset everything")) change(engine, "Reset the look", [](StudioEngine& e) { e.getLook() = Look{}; });
    ImGui::TextDisabled("A scene with its own Look effect uses that one instead.");
    ImGui::End();
}

} // namespace bbfx
