#include "MeterPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../../core/GraphicsMemory.h"
#include "../../core/Meter.h"

#include <imgui.h>

#include <algorithm>
#include <vector>

namespace bbfx {

void MeterPanel::show(bool on) {
    if (on == mShown) return;
    mShown = on;
    if (on) Meter::instance().look();
    else Meter::instance().rest();
}

/// Un nœud garde le nom que l'utilisateur lui a donné.
static std::string shownName(const Meter::Line& line) {
    const auto& language = Language::instance();
    if (line.track == Meter::Nodes) return line.name == "(editor)" ? tr(line.name) : line.name;
    if (line.track == Meter::Effects) return language.choiceName("PostProcessNode", line.name);
    return line.track == Meter::Outputs ? language.partName(line.name) : tr(line.name);
}

void MeterPanel::render() {
    if (!ImGui::Begin(trLabel("Performance Meter"))) { ImGui::End(); return; }
    auto& meter = Meter::instance();
    const float budget = 1000.0f / 60.0f;

    // ── L'image entière ──
    const auto bar = [&](const char* label, float value, const std::array<float, Meter::kKept>& history) {
        const bool heavy = value > budget;
        ImGui::TextColored(heavy ? ImVec4(1.0f, 0.45f, 0.35f, 1.0f) : ImVec4(0.75f, 0.9f, 0.8f, 1.0f), "%s  %5.2f ms", tr(label), value);
        sameLineAt(170.0f);
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const ImVec2 size(ImGui::GetContentRegionAvail().x, 38.0f);
        ImGui::PushID(label);
        ImGui::PlotHistogram("##history", history.data(), Meter::kKept, meter.getCursor() + 1, nullptr, 0.0f, 2.0f * budget, size);
        ImGui::PopID();
        // Le trait des 60 images par seconde.
        ImGui::GetWindowDrawList()->AddLine({at.x, at.y + size.y * 0.5f}, {at.x + size.x, at.y + size.y * 0.5f}, IM_COL32(255, 200, 80, 120));
    };
    bar(trLater("Processor"), meter.getCpu(), meter.getCpuHistory());
    bar(trLater("Graphics"), meter.getGpu(), meter.getGpuHistory());
    if (mMemoryAge++ % 30 == 0) mMemory = graphicsMemory();
    if (mMemory) {
        const float part = mMemory->used / std::max(mMemory->budget, 1.0f);
        ImGui::TextColored(part > 0.9f ? ImVec4(1.0f, 0.45f, 0.35f, 1.0f) : ImVec4(0.75f, 0.9f, 0.8f, 1.0f), tr("Graphics memory: %.0f of %.0f MB"), mMemory->used, mMemory->budget);
    }
    const Meter::Line* top = nullptr;
    for (const auto track : {Meter::Nodes, Meter::Effects}) {
        const auto* line = meter.getHeaviest(track);
        if (line && (!top || line->cost() > top->cost())) top = line;
    }
    if (top) ImGui::Text(tr("Heaviest: %s, %.2f ms (%s)"), shownName(*top).c_str(), top->cost(), top->cpu > top->gpu ? tr("processor") : tr("graphics"));
    ImGui::Checkbox(trLabel("Freeze the order"), &mFrozen);

    // ── Le détail ──
    static const char* kinds[] = {trLater("Node"), "", trLater("Effect"), trLater("Phase"), trLater("Output"), trLater("Panel")};
    static std::vector<const Meter::Line*> lines;
    const auto flags = ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV;
    if (ImGui::BeginTable("lines", 5, flags)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        fixedColumn(trLabel("Kind"), 60.0f);
        ImGui::TableSetupColumn(trLabel("Name"), ImGuiTableColumnFlags_WidthStretch, 4.0f);
        fixedColumn(trLabel("Processor"), 80.0f, ImGuiTableColumnFlags_PreferSortDescending);
        fixedColumn(trLabel("Graphics"), 80.0f, ImGuiTableColumnFlags_PreferSortDescending | ImGuiTableColumnFlags_DefaultSort);
        ImGui::TableSetupColumn(trLabel("History"), ImGuiTableColumnFlags_NoSort | ImGuiTableColumnFlags_WidthStretch, 0.7f);
        ImGui::TableHeadersRow();
        lines.clear();
        for (const auto& line : meter.getLines()) if (!line.name.empty()) lines.push_back(&line);
        const auto* sort = ImGui::TableGetSortSpecs();
        const int column = !mFrozen && sort && sort->SpecsCount ? sort->Specs[0].ColumnIndex : 1;
        const bool down = sort && sort->SpecsCount && sort->Specs[0].SortDirection == ImGuiSortDirection_Descending;
        std::sort(lines.begin(), lines.end(), [&](const Meter::Line* a, const Meter::Line* b) {
            const auto key = [&](const Meter::Line* l) { return column == 2 ? l->cpu : column == 3 ? l->gpu : column == 0 ? static_cast<float>(l->track) : 0.0f; };
            if (key(a) != key(b)) return down ? key(a) > key(b) : key(a) < key(b);
            return column == 1 && down && !mFrozen ? a->name > b->name : a->name < b->name;
        });
        // Seules les lignes visibles se dessinent : le panneau pesait autant que ce qu'il mesure.
        ImGuiListClipper visible;
        visible.Begin(static_cast<int>(lines.size()));
        while (visible.Step()) for (int row = visible.DisplayStart; row < visible.DisplayEnd; ++row) {
            const auto* line = lines[static_cast<std::size_t>(row)];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", tr(kinds[line->track]));
            ImGui::TableNextColumn();
            ImGui::PushID(line);
            const auto whole = shownName(*line);
            const auto fitted = fitText(whole, ImGui::GetContentRegionAvail().x);
            const bool overName = fitted != whole && ImGui::TableGetHoveredColumn() == 1;
            if (ImGui::Selectable((fitted + "###" + line->name).c_str(), false, ImGuiSelectableFlags_SpanAllColumns) && line->track == Meter::Nodes && onChoose) onChoose(line->name);
            if (overName && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", whole.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", line->cpu);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Highest: %.2f ms"), line->cpuTop);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", line->gpu);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Highest: %.2f ms"), line->gpuTop);
            ImGui::TableNextColumn();
            ImGui::PlotLines("##history", line->history.data(), Meter::kKept, meter.getCursor() + 1, nullptr, 0.0f, std::max(0.05f, line->cpuTop + line->gpuTop), {-1.0f, ImGui::GetTextLineHeight()});
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

} // namespace bbfx
