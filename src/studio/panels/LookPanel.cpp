#include "LookPanel.h"
#include "../render/HdrChain.h"
#include "../../core/Language.h"

#include "../StudioEngine.h"
#include "../commands/CommandManager.h"

#include <algorithm>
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
    if (!ImGui::Begin(trLabel("Look"))) { ImGui::End(); return; }

    // Les curseurs laissent leur place aux noms : tous de la même largeur, d'après le nom le plus long.
    float widest = std::max(ImGui::CalcTextSize(tr("Mood")).x, ImGui::CalcTextSize(tr("Color table")).x);
    if (engine.isHdr()) for (const auto& setting : lookSettings()) widest = std::max(widest, ImGui::CalcTextSize(tr(setting.label)).x);
    const float room = ImGui::GetContentRegionAvail().x;
    const float field = std::max(0.3f * room, room - widest - ImGui::GetStyle().ItemInnerSpacing.x);

    int pipeline = engine.isHdr() ? 1 : 0;
    ImGui::SetNextItemWidth(field);
    if (ImGui::Combo(trLabel("Image"), &pipeline, (std::string(tr("Classic (3.5)")) + '\0' + tr("High dynamic range") + '\0').c_str()))
        change(engine, tr("Choose the image"), [&](StudioEngine& e) { e.setHdr(pipeline == 1); });
    if (!engine.isHdr()) {
        ImGui::TextWrapped(tr("The classic image of BBFx 3.5. Switch to high dynamic range for real light: glow, film curve, moods, soft shadows and haze."));
        ImGui::End();
        return;
    }

    auto& look = engine.getLook();
    ImGui::SetNextItemWidth(field);
    if (ImGui::BeginCombo(trLabel("Mood"), tr(moodAt(look.get("mood")).label))) {
        for (int i = 0; i < static_cast<int>(moods().size()); ++i)
            if (ImGui::Selectable(trLabel(moods()[i].label), i == static_cast<int>(look.get("mood"))))
                change(engine, tr("Choose the mood"), [i](StudioEngine& e) { e.getLook().values["mood"] = static_cast<float>(i); });
        ImGui::EndCombo();
    }

    static const std::map<std::string, const char*> titles = {{"exposure", trLater("Light")}, {"mood_amount", trLater("Colors")}, {"antialias", trLater("Finishing")}};
    for (const auto& setting : lookSettings()) {
        if (std::string(setting.name) == "mood") continue;
        if (const auto title = titles.find(setting.name); title != titles.end()) ImGui::SeparatorText(tr(title->second));
        float value = look.get(setting.name);
        const Look before = look;
        ImGui::SetNextItemWidth(field);
        if (ImGui::SliderFloat(trLabel(setting.label), &value, setting.low, setting.high, "%.2f")) look.values[setting.name] = value;
        if (ImGui::IsItemActivated()) mBefore = before;
        if (ImGui::IsItemDeactivatedAfterEdit()) record(engine, tr("Adjust the look"), true, mBefore);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("%s\nRight click: back to %.2f"), tr(setting.tip), setting.start);
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
            change(engine, tr("Reset a setting"), [&](StudioEngine& e) { e.getLook().values.erase(setting.name); });
        if (std::string(setting.name) != "table_amount") continue;

        if (!mTyping) mTable = look.table;
        ImGui::SetNextItemWidth(field);
        const bool done = ImGui::InputTextWithHint(trLabel("Color table"), tr("file.cube or strip.png"), &mTable, ImGuiInputTextFlags_EnterReturnsTrue);
        mTyping = ImGui::IsItemActive();
        if (done || ImGui::IsItemDeactivatedAfterEdit()) {
            if (!mTable.empty() && !Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(mTable))
                ImGui::OpenPopup("NoTable");
            else if (mTable != look.table)
                change(engine, tr("Choose a color table"), [&](StudioEngine& e) { e.getLook().table = mTable; });
        }
        if (ImGui::BeginPopup("NoTable")) { ImGui::TextUnformatted(tr("BBFx does not find this file. Copy it into resources/materials/textures,\nnext to the program, then start BBFx again.")); ImGui::EndPopup(); }
        if (look.table != mChecked) { mChecked = look.table; mProblem = HdrChain::tableProblem(mChecked); }
        if (!mProblem.empty()) ImGui::TextWrapped("%s", trWith("This color table cannot be used: {}", mProblem).c_str());
    }
    if (ImGui::Button(trLabel("Reset everything"))) change(engine, tr("Reset the look"), [](StudioEngine& e) { e.getLook() = Look{}; });
    ImGui::TextDisabled(tr("A scene with its own Look effect uses that one instead."));
    ImGui::End();
}

} // namespace bbfx
