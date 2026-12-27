#include "MeterPanel.h"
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

void MeterPanel::render() {
    if (!ImGui::Begin("Performance Meter")) { ImGui::End(); return; }
    auto& meter = Meter::instance();
    const float budget = 1000.0f / 60.0f;

    // ── L'image entière ──
    const auto bar = [&](const char* label, float value, const std::array<float, Meter::kKept>& history) {
        const bool heavy = value > budget;
        ImGui::TextColored(heavy ? ImVec4(1.0f, 0.45f, 0.35f, 1.0f) : ImVec4(0.75f, 0.9f, 0.8f, 1.0f), "%-10s %5.2f ms", label, value);
        ImGui::SameLine(170.0f);
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const ImVec2 size(ImGui::GetContentRegionAvail().x, 38.0f);
        ImGui::PlotHistogram(label, history.data(), Meter::kKept, meter.getCursor() + 1, nullptr, 0.0f, 2.0f * budget, size);
        // Le trait des 60 images par seconde.
        ImGui::GetWindowDrawList()->AddLine({at.x, at.y + size.y * 0.5f}, {at.x + size.x, at.y + size.y * 0.5f}, IM_COL32(255, 200, 80, 120));
    };
    bar("Processor", meter.getCpu(), meter.getCpuHistory());
    bar("Graphics", meter.getGpu(), meter.getGpuHistory());
    if (mMemoryAge++ % 30 == 0) mMemory = graphicsMemory();
    if (mMemory) {
        const float part = mMemory->used / std::max(mMemory->budget, 1.0f);
        ImGui::TextColored(part > 0.9f ? ImVec4(1.0f, 0.45f, 0.35f, 1.0f) : ImVec4(0.75f, 0.9f, 0.8f, 1.0f), "Graphics memory: %.0f of %.0f MB", mMemory->used, mMemory->budget);
    }
    const Meter::Line* top = nullptr;
    for (const auto track : {Meter::Nodes, Meter::Effects}) {
        const auto* line = meter.getHeaviest(track);
        if (line && (!top || line->cost() > top->cost())) top = line;
    }
    if (top) ImGui::Text("Heaviest: %s, %.2f ms (%s)", top->name.c_str(), top->cost(), top->cpu > top->gpu ? "processor" : "graphics");
    ImGui::Checkbox("Freeze the order", &mFrozen);

    // ── Le détail ──
    static const char* kinds[] = {"Node", "", "Effect", "Step", "Output", "Panel"};
    static std::vector<const Meter::Line*> lines;
    const auto flags = ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV;
    if (ImGui::BeginTable("lines", 5, flags)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Processor", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, 80.0f);
        ImGui::TableSetupColumn("Graphics", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending | ImGuiTableColumnFlags_DefaultSort, 80.0f);
        ImGui::TableSetupColumn("History", ImGuiTableColumnFlags_NoSort);
        ImGui::TableHeadersRow();
        lines.clear();
        for (const auto& line : meter.getLines()) if (!line.name.empty()) lines.push_back(&line);
        const auto* sort = ImGui::TableGetSortSpecs();
        const int column = !mFrozen && sort && sort->SpecsCount ? sort->Specs[0].ColumnIndex : 1;
        const bool down = sort && sort->SpecsCount && sort->Specs[0].SortDirection == ImGuiSortDirection_Descending;
        std::sort(lines.begin(), lines.end(), [&](const Meter::Line* a, const Meter::Line* b) {
            const auto key = [&](const Meter::Line* l) { return column == 2 ? l->cpu : column == 3 ? l->gpu : column == 0 ? static_cast<float>(l->track) : 0.0f; };
            if (key(a) != key(b)) return down ? key(a) > key(b) : key(a) < key(b);
            return a->name < b->name;
        });
        // Seules les lignes visibles se dessinent : le panneau pesait autant que ce qu'il mesure.
        ImGuiListClipper visible;
        visible.Begin(static_cast<int>(lines.size()));
        while (visible.Step()) for (int row = visible.DisplayStart; row < visible.DisplayEnd; ++row) {
            const auto* line = lines[static_cast<std::size_t>(row)];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", kinds[line->track]);
            ImGui::TableNextColumn();
            ImGui::PushID(line);
            if (ImGui::Selectable(line->name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns) && line->track == Meter::Nodes && onChoose) onChoose(line->name);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", line->cpu);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Highest: %.2f ms", line->cpuTop);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", line->gpu);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Highest: %.2f ms", line->gpuTop);
            ImGui::TableNextColumn();
            ImGui::PlotLines("##history", line->history.data(), Meter::kKept, meter.getCursor() + 1, nullptr, 0.0f, std::max(0.05f, line->cpuTop + line->gpuTop), {-1.0f, ImGui::GetTextLineHeight()});
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

} // namespace bbfx
