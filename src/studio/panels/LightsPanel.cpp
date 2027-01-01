#include "LightsPanel.h"
#include "DmxTapeBar.h"
#include "PanelText.h"
#include "../LightConsent.h"
#include "../LightRig.h"
#include "../SettingsManager.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../commands/EditCommands.h"
#include "../commands/NodeCommands.h"
#include "../nodes/FixtureNode.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/Stage.h"
#include "../../light/Desk.h"
#include "../../light/DmxReceiver.h"

#include <imgui.h>
#include <imgui_stdlib.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <set>
#include <thread>
#include <utility>

namespace bbfx {

using light::Desk;
using light::DmxReceiver;
using light::DmxUniverses;
using light::FixtureLibrary;
using light::Route;

static constexpr ImVec4 kGood{0.45f, 0.9f, 0.55f, 1.0f}, kBad{1.0f, 0.55f, 0.35f, 1.0f}, kClash{1.0f, 0.36f, 0.32f, 1.0f}, kFollows{0.5f, 0.76f, 1.0f, 1.0f};
static constexpr int kColumns = 32, kRows = 16;

/// La couleur d'une ligne du parc : deux voisines ne se ressemblent jamais.
static ImU32 colorOf(int rank, float value = 0.95f, float alpha = 1.0f) {
    return ImColor::HSV(std::fmod(0.08f + static_cast<float>(rank) * 0.618034f, 1.0f), 0.6f, value, alpha);
}

/// Ce texte coupé à la place qui reste, et entier au survol.
static void fittedText(const std::string& text) {
    const auto shown = fitText(text, ImGui::GetContentRegionAvail().x);
    ImGui::TextUnformatted(shown.c_str());
    if (shown != text) ImGui::SetItemTooltip("%s", text.c_str());
}

static void badText(const std::string& text) {
    ImGui::PushStyleColor(ImGuiCol_Text, kBad);
    ImGui::TextWrapped("%s", text.c_str());
    ImGui::PopStyleColor();
}

// ── Silhouettes ──────────────────────────────────────────────────────────────

void LightsPanel::drawLamp(ImDrawList& list, ImVec2 from, float size, const std::string& kind, const light::FixtureProfile* profile, unsigned light) {
    const ImU32 body = IM_COL32(74, 78, 90, 255), edge = IM_COL32(128, 134, 150, 255);
    const auto at = [&](float x, float y) { return ImVec2{from.x + size * x, from.y + size * y}; };
    const auto box = [&](float x0, float y0, float x1, float y1, float round = 0.05f) {
        list.AddRectFilled(at(x0, y0), at(x1, y1), body, size * round);
        list.AddRect(at(x0, y0), at(x1, y1), edge, size * round);
    };
    const auto lens = [&](float x, float y, float radius) {
        list.AddCircleFilled(at(x, y), size * radius, light);
        list.AddCircle(at(x, y), size * radius, edge);
    };
    if (kind == "beam" || kind == "spot" || kind == "wash") {
        const float wide = kind == "wash" ? 0.21f : 0.15f;
        box(0.24f, 0.06f, 0.76f, 0.24f);                                            // embase
        box(0.22f, 0.24f, 0.31f, 0.66f, 0.02f);                                     // lyre
        box(0.69f, 0.24f, 0.78f, 0.66f, 0.02f);
        box(0.5f - wide, 0.36f, 0.5f + wide, 0.84f, 0.08f);                         // tête
        list.AddRectFilled(at(0.5f - wide * 0.85f, 0.84f), at(0.5f + wide * 0.85f, 0.93f), light, size * 0.03f);
    } else if (kind == "matrix" || kind == "bar" || kind == "tube") {
        const int columns = std::clamp(profile ? profile->cells.columns : kind == "matrix" ? 5 : 8, 1, 15);
        const int rows = std::clamp(profile ? profile->cells.rows : kind == "matrix" ? 5 : 1, 1, 15);
        const float real = profile && profile->size.x > 0.0f ? std::clamp(profile->size.y / profile->size.x, 0.12f, 4.0f) : kind == "matrix" ? 1.0f : 0.16f;
        const float wide = real > 1.0f ? 0.84f / real : 0.84f, high = std::max(wide * real, 0.13f);
        const float x0 = 0.5f - wide * 0.5f, y0 = 0.5f - high * 0.5f;
        box(x0, y0, x0 + wide, y0 + high, 0.03f);
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column) {
                const float cx = x0 + wide * (static_cast<float>(column) + 0.5f) / static_cast<float>(columns), cy = y0 + high * (static_cast<float>(row) + 0.5f) / static_cast<float>(rows);
                list.AddCircleFilled(at(cx, cy), std::max(size * std::min(wide / static_cast<float>(columns), high / static_cast<float>(rows)) * 0.36f, 0.8f), light, 8);
            }
    } else if (kind == "blinder") {
        box(0.1f, 0.28f, 0.9f, 0.72f);
        lens(0.31f, 0.5f, 0.165f);
        lens(0.69f, 0.5f, 0.165f);
    } else if (kind == "strobe") {
        box(0.08f, 0.3f, 0.92f, 0.7f);
        list.AddRectFilled(at(0.15f, 0.42f), at(0.85f, 0.58f), light, size * 0.02f);
    } else if (kind == "profile") {
        box(0.12f, 0.4f, 0.5f, 0.66f);
        box(0.5f, 0.44f, 0.84f, 0.62f, 0.02f);
        list.AddRectFilled(at(0.84f, 0.43f), at(0.9f, 0.63f), light, size * 0.02f);
        list.AddLine(at(0.36f, 0.4f), at(0.36f, 0.18f), edge, std::max(size * 0.03f, 1.0f));
    } else if (kind == "dimmer") {
        box(0.16f, 0.2f, 0.84f, 0.8f);
        for (int i = 0; i < 4; ++i) list.AddRectFilled(at(0.26f + static_cast<float>(i) * 0.13f, 0.34f), at(0.33f + static_cast<float>(i) * 0.13f, 0.66f), light, size * 0.02f);
    } else {                                                                        // PAR, lampe seule
        list.AddBezierQuadratic(at(0.2f, 0.52f), at(0.5f, -0.06f), at(0.8f, 0.52f), edge, std::max(size * 0.04f, 1.0f));
        list.AddCircleFilled(at(0.5f, 0.56f), size * 0.33f, body);
        lens(0.5f, 0.56f, 0.24f);
    }
}

// ── Fenêtre ──────────────────────────────────────────────────────────────────

void LightsPanel::render(bool* open) {
    if (!*open) return;
    if (auto done = FixtureLibrary::instance().imported())
        if (const auto error = take(std::move(*done)); !error.empty()) ToastSystem::instance().toast(error, ToastSeverity::Error, 8.0f);
    const float em = ImGui::GetFontSize();
    const auto room = ImGui::GetMainViewport()->WorkSize;           // un petit écran la montre entière
    ImGui::SetNextWindowSize({std::min(em * 74.0f, room.x * 0.94f), std::min(em * 46.0f, room.y * 0.88f)}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, {0.5f, 0.5f});
    if (ImGui::Begin(trLabel("Lights"), open)) {
        mDesk.render();
        renderLocated();
        ImGui::Spacing();
        if (ImGui::BeginTabBar("##tabs")) {
            const int asked = std::exchange(mAsked, -1);
            const auto tab = [asked](const char* label, int number, auto&& draw) {
                if (!ImGui::BeginTabItem(trLabel(label), nullptr, asked == number ? ImGuiTabItemFlags_SetSelected : 0)) return;
                draw();
                ImGui::EndTabItem();
            };
            tab(trLater("Rig"), 0, [this] { renderRig(); });
            tab(trLater("DMX map"), 1, [this] { renderMap(); });
            tab(trLater("Boxes"), 2, [this] { renderBoxes(); });
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
}

void LightsPanel::change(const std::string& node, Wanted wanted) {
    mHost.later([node, wanted = std::move(wanted)] {
        auto* found = Animator::instance()->getRegisteredNode(node);
        if (!found || !found->getParamSpec()) return;
        auto all = std::make_unique<CompoundCommand>(trWith("Set {}", node));
        for (const auto& [setting, value] : wanted) {
            const auto* param = found->getParamSpec()->getParam(setting);
            if (!param) continue;
            const auto before = ParamValueSnapshot::of(*param);
            auto after = before;
            if (const auto* number = std::get_if<int>(&value)) after.i = *number;
            else after.s = std::get<std::string>(value);
            if (after != before) all->add(std::make_unique<EditParamCommand>(node, setting, before, after));
        }
        if (!all->empty()) CommandManager::instance().execute(std::move(all));
    });
}

// ── Le parc ──────────────────────────────────────────────────────────────────

static std::string powerOf(float watts) { return watts >= 1000.0f ? trWith("{} kW", std::format("{:.1f}", watts / 1000.0f)) : trWith("{} W", std::format("{:.0f}", watts)); }

void LightsPanel::renderRig() {
    const auto& patch = LightPatch::now();
    renderRigButtons(patch);
    if (patch.lines.empty()) {
        ImGui::Spacing();
        quietText(tr("No lamp yet. Add some from the library, or import a rig from another program: they light the scene, and BBFx can drive the real ones."));
    } else {
        std::vector<std::pair<const LightPatch::Line*, const std::string*>> clashes;
        for (const auto& line : patch.lines) for (const auto& rival : line.rivals) if (line.name < rival) clashes.emplace_back(&line, &rival);
        for (std::size_t i = 0; i < clashes.size() && i < 3; ++i)
            ImGui::TextColored(kClash, "%s", trWith("{} and {} use the same channels", clashes[i].first->name, *clashes[i].second).c_str());
        static constexpr auto kTable = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp;
        const int columns = patch.hasScenes ? 9 : 8;
        if (ImGui::BeginTable("##rig", columns, kTable)) {
            const float em = ImGui::GetFontSize();
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(trLabel("Name"), ImGuiTableColumnFlags_WidthStretch, 1.5f);
            ImGui::TableSetupColumn(trLabel("Model"), ImGuiTableColumnFlags_WidthStretch, 1.2f);
            ImGui::TableSetupColumn(trLabel("Mode"), ImGuiTableColumnFlags_WidthStretch, 2.1f);
            static constexpr auto kKept = ImGuiTableColumnFlags_NoResize;       // leur largeur suit la langue, elle n'est pas gardée
            fixedColumn(trLabel("Lamps"), em * 3.4f, kKept);
            fixedColumn(trLabel("Universe"), em * 3.4f, kKept);
            fixedColumn(trLabel("Channel"), em * 3.6f, kKept);
            const bool follows = std::ranges::any_of(patch.lines, &LightPatch::Line::network);
            fixedColumn(trLabel("Addresses"), em * 8.6f + (follows ? ImGui::CalcTextSize(tr("desk")).x + ImGui::GetStyle().ItemSpacing.x : 0.0f), kKept);
            if (patch.hasScenes) ImGui::TableSetupColumn(trLabel("Scene"), ImGuiTableColumnFlags_WidthStretch, 0.9f);
            ImGui::TableSetupColumn("##locate", ImGuiTableColumnFlags_WidthFixed | kKept, wideEnough(trLabel("Locate"), 0.0f));
            ImGui::TableHeadersRow();
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(patch.lines.size()));
            while (clipper.Step())
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) renderLine(patch.lines[static_cast<std::size_t>(i)]);
            ImGui::EndTable();
        }
    }
    renderLibrary();
    renderPlaced();
}

void LightsPanel::renderRigButtons(const LightPatch& patch) {
    if (ImGui::Button(trLabel("Add lamps"))) openLibrary({});
    sameLineIfFits(trLabel("Import a file"));
    if (ImGui::Button(trLabel("Import a file"))) askImport();
    ImGui::SetItemTooltip("%s", tr("A lamp (GDTF, QLC+, Open Fixture Library) or a whole rig (MVR)"));
    if (FixtureLibrary::instance().isImporting()) {
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", tr("Reading the file..."));
    }
    if (patch.lines.empty()) return;
    sameLineIfFits(trLabel("Number them"));
    if (ImGui::Button(trLabel("Number them"))) ImGui::OpenPopup("##number");
    ImGui::SetItemTooltip("%s", tr("The DMX addresses of every lamp"));
    if (ImGui::BeginPopup("##number")) {
        if (ImGui::MenuItem(trLabel("In a row, from universe 1"))) mHost.later([] { LightPatch::numberFrom(1); });
        if (ImGui::MenuItem(trLabel("Keep the addresses as they are now"))) mHost.later([] { LightPatch::keepAddresses(); });
        ImGui::SetItemTooltip("%s", tr("Adding a lamp will no longer move the others: do it once the real lamps are set"));
        if (ImGui::MenuItem(trLabel("Automatic: each one after the others"))) mHost.later([] { LightPatch::setAutomatic(); });
        ImGui::EndPopup();
    }
    sameLineIfFits(trLabel("Patch sheet"));
    if (ImGui::Button(trLabel("Patch sheet"))) saveSheet();
    ImGui::SetItemTooltip("%s", tr("A table of every lamp and its address, to open in a spreadsheet or to print"));
    std::string sum = trCounted(patch.lamps, "%d lamp", "%d lamps") + ", " + trCounted(static_cast<long long>(patch.universes.size()), "%d universe", "%d universes");
    if (patch.watts > 0.0f) sum += ", " + powerOf(patch.watts);
    if (patch.weight > 0.0f) sum += ", " + trWith("{} kg", std::format("{:.0f}", patch.weight));
    sameLineIfFits(ImGui::CalcTextSize(sum.c_str()).x);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", sum.c_str());
}

/// Un appareil repéré reste allumé à fond : c'est dit au-dessus des onglets, quel que soit celui qui est ouvert.
void LightsPanel::renderLocated() {
    auto& desk = Desk::instance();
    const auto* line = desk.located.empty() ? nullptr : LightPatch::now().find(desk.located);
    if (!line) return;
    ImGui::PushID("located");
    ImGui::AlignTextToFramePadding();
    const bool one = desk.locatedLamp >= 0 && desk.locatedLamp < static_cast<int>(line->addresses.size());
    const auto& at = one ? line->addresses[static_cast<std::size_t>(desk.locatedLamp)] : light::Address{};
    ImGui::TextColored({1.0f, 0.85f, 0.4f, 1.0f}, "%s", one ? trWith("{}: lamp {} of {}, address {}.{}", line->name, desk.locatedLamp + 1, line->count, at.universe, at.channel).c_str()
                                                       : trWith("{}: every lamp is lit", line->name).c_str());
    const int last = line->count - 1;
    if (line->count > 1) {
        sameLineIfFits(trLabel("One by one"));
        if (ImGui::ArrowButton("##previous", ImGuiDir_Left)) desk.locatedLamp = desk.locatedLamp <= 0 ? last : desk.locatedLamp - 1;
        ImGui::SetItemTooltip("%s", tr("The lamp before"));
        ImGui::SameLine();
        if (ImGui::ArrowButton("##next", ImGuiDir_Right)) desk.locatedLamp = desk.locatedLamp >= last ? 0 : desk.locatedLamp + 1;
        ImGui::SetItemTooltip("%s", tr("The next lamp"));
        if (one) {
            sameLineIfFits(trLabel("All of them"));
            if (ImGui::Button(trLabel("All of them"))) desk.locatedLamp = -1;
        }
    }
    sameLineIfFits(trLabel("Done"));
    if (ImGui::Button(trLabel("Done"))) {
        desk.located.clear();
        desk.locatedLamp = -1;
    }
    ImGui::PopID();
}

/// Un appareil de BBFx porte un nom de genre, qui se traduit ; celui d'une marque est un nom propre.
static std::string modelText(const std::string& id, const std::string& model) {
    if (!id.starts_with("bbfx/")) return model;
    const auto name = Language::instance().choiceName("FixtureNode", id);
    return name == id ? model : name;
}

/// Le mode et son nombre de canaux, dit une seule fois : beaucoup de fiches nomment leurs modes « 16 channels » ou « 16ch ».
static std::string modeText(const std::string& known, int channels) {
    const auto count = trCounted(channels, "%d channel", "%d channels");
    if (known.empty() || known == std::format("{} channels", channels) || known == std::format("{} channel", channels)) return count;
    const auto name = Language::instance().choiceName("FixtureNode", known);
    const auto number = std::to_string(channels);
    for (auto at = name.find(number); at != std::string::npos; at = name.find(number, at + 1)) {
        const auto after = at + number.size();
        const bool alone = (at == 0 || !std::isdigit(static_cast<unsigned char>(name[at - 1]))) && (after == name.size() || !std::isdigit(static_cast<unsigned char>(name[after])));
        if (alone && name.find_first_of("cC", after) == name.find_first_not_of(" -", after) && after < name.size()) return name;
    }
    return name + ", " + count;
}

/// L'adresse de chaque appareil, celle à régler sur lui, et qui prend les mêmes canaux.
static std::string addressTip(const LightPatch::Line& line) {
    static constexpr std::size_t kMost = 20;
    std::string tip;
    if (!line.rivals.empty()) {
        std::string rivals;
        for (const auto& one : line.rivals) rivals += (rivals.empty() ? "" : ", ") + one;
        tip = trWith("Same channels as {}: they would light up together", rivals) + "\n";
    }
    for (std::size_t i = 0; i < line.addresses.size() && i < kMost; ++i)
        tip += trWith("Lamp {}: address {}.{}", i + 1, line.addresses[i].universe, line.addresses[i].channel) + "\n";
    if (line.addresses.size() > kMost) tip += trWith("and {} more", line.addresses.size() - kMost) + "\n";
    return tip + tr("The universe, then the channel to set on the lamp");
}

void LightsPanel::renderLine(const LightPatch::Line& line) {
    auto& desk = Desk::instance();
    auto* node = dynamic_cast<FixtureNode*>(Animator::instance()->getRegisteredNode(line.name));
    if (!node) return;                                      // il vient de partir ; la ligne le suit à la prochaine lecture
    auto* spec = node->getParamSpec();
    const bool clash = !line.rivals.empty();
    ImGui::PushID(line.name.c_str());
    ImGui::TableNextRow(0, ImGui::GetFrameHeight() + 4.0f);
    ImGui::TableNextColumn();
    const float high = ImGui::GetFrameHeight();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    if (!line.enabled) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, {0.0f, 0.5f});
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + high + 6.0f);
    const auto name = fitText(line.name, ImGui::GetContentRegionAvail().x);
    if (ImGui::Selectable((name + "###" + line.name).c_str(), mHost.selected && mHost.selected() == line.name, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap, {0.0f, high}))
        mHost.select(line.name);
    ImGui::PopStyleVar();
    if (name != line.name && ImGui::IsItemHovered() && ImGui::TableGetHoveredColumn() == 0) ImGui::SetTooltip("%s", line.name.c_str());
    // Placé tout seul, il montre l'univers où il se trouve vraiment ; en écrire un l'y fait commencer.
    const bool placed = line.automatic && !line.addresses.empty();
    const auto first = placed ? line.addresses.front() : light::Address{spec->getParam("universe")->intVal, spec->getParam("channel")->intVal};
    const auto settle = [&](light::Address at) { mHost.later([name = line.name, at] { LightPatch::setAddress(name, at); }); };
    if (ImGui::BeginPopupContextItem("##line")) {
        if (ImGui::MenuItem(trLabel("Change the model"))) mHost.later([this, name = line.name] { openLibrary(name); });
        if (ImGui::MenuItem(trLabel("Automatic address"), nullptr, line.automatic)) settle({first.universe, line.automatic ? first.channel : 0});
        if (ImGui::MenuItem(trLabel("Follow the lighting desk"), nullptr, line.network)) change(line.name, {{"source", line.network ? "show" : "network"}});
        ImGui::SetItemTooltip("%s", tr("A desk that sends to this PC drives these lamps; the looks and the patterns of BBFx no longer do"));
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Delete"))) mHost.later([name = line.name, lua = mHost.lua] { deleteNodes({name}, *lua); });
        ImGui::EndPopup();
    }
    drawLamp(*ImGui::GetWindowDrawList(), at, high, line.kind, &node->getProfile(), line.enabled ? colorOf(line.rank) : IM_COL32(70, 72, 80, 255));

    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    const auto model = line.known ? modelText(line.profile, line.model) : line.profile;
    if (line.known) ImGui::TextUnformatted(fitText(model, ImGui::GetContentRegionAvail().x).c_str());
    else ImGui::TextColored(kBad, "%s", fitText(model, ImGui::GetContentRegionAvail().x).c_str());
    if (ImGui::IsItemHovered()) {
        if (line.known) ImGui::SetTooltip("%s %s\n%s", line.maker.c_str(), model.c_str(), LightPatch::kindName(line.kind));
        else ImGui::SetTooltip("%s", trWith("{} is not in the library of this PC: a plain lamp stands for it. Import its file", line.profile).c_str());
    }

    ImGui::TableNextColumn();
    const auto& modes = node->getProfile().modes;
    ImGui::SetNextItemWidth(-1.0f);
    const auto mode = modeText(line.mode, line.footprint);
    if (ImGui::BeginCombo("##mode", mode.c_str(), modes.size() > 1 ? 0 : ImGuiComboFlags_NoArrowButton)) {
        for (std::size_t i = 0; i < modes.size(); ++i)
            if (ImGui::Selectable(std::format("{}###mode{}", modeText(modes[i].name, modes[i].footprint()), i).c_str(), modes[i].name == line.mode) && modes[i].name != line.mode)
                change(line.name, {{"mode", modes[i].name}});
        ImGui::EndCombo();
    }
    if (!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId)) ImGui::SetItemTooltip("%s\n%s", mode.c_str(), tr("Its channel mode: the same one as on the menu of the real lamp"));

    const auto number = [&](const char* id, const char* setting, int low, int most, int value) {
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-1.0f);
        if (mField.number(id, value, low, most)) change(line.name, {{setting, value}});
    };
    number("##count", "count", 1, FixtureNode::kMostLamps, spec->getParam("count")->intVal);
    if (placed) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    number("##universe", "universe", 1, 63999, first.universe);
    if (placed) ImGui::PopStyleColor();

    ImGui::TableNextColumn();
    auto channel = line.automatic ? std::string() : std::to_string(first.channel);
    ImGui::SetNextItemWidth(-1.0f);
    if (mField.text("##channel", tr("auto"), channel, ImGuiInputTextFlags_CharsDecimal))
        if (const int typed = std::clamp(std::atoi(channel.c_str()), 0, 512); typed > 0 || !line.automatic) settle({first.universe, typed});
    ImGui::SetItemTooltip("%s", tr("First channel of the first lamp. Empty: right after the other lamps"));

    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    if (line.addresses.empty() || line.footprint < 1) ImGui::TextDisabled("%s", tr("none"));
    else {
        const auto& start = line.addresses.front();
        const auto last = line.last();
        const auto text = std::format("{}.{} - {}.{}", start.universe, start.channel, last.universe, last.channel);
        if (clash) ImGui::TextColored(kClash, "%s", text.c_str());
        else ImGui::TextUnformatted(text.c_str());
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", addressTip(line).c_str());
    }
    if (line.network) {
        ImGui::SameLine();
        ImGui::TextColored(kFollows, "%s", tr("desk"));
        ImGui::SetItemTooltip("%s", tr("A lighting desk drives these lamps. Right-click the line to take them back"));
    }
    if (ImGui::TableGetColumnCount() > 8) {
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        if (line.scene.empty()) ImGui::TextDisabled("%s", tr("all"));
        else ImGui::TextUnformatted(line.scene.c_str());
    }

    ImGui::TableNextColumn();
    const bool located = desk.located == line.name;
    if (located) ImGui::PushStyleColor(ImGuiCol_Button, {0.6f, 0.5f, 0.12f, 1.0f});
    if (ImGui::Button(trLabel("Locate"))) {
        desk.located = located ? std::string() : line.name;
        desk.locatedLamp = -1;
    }
    if (located) ImGui::PopStyleColor();
    ImGui::SetItemTooltip("%s", tr("Lights it fully and steadily, on the picture and for real, to find it"));
    if (!line.enabled) ImGui::PopStyleColor();
    ImGui::PopID();
}

void LightsPanel::saveSheet() {
    mHost.later([this] {
        const auto path = mHost.saveFile("CSV\0*.csv\0", tr("Save the patch sheet"), "patch.csv");
        if (path.empty()) return;
        // Le séparateur que les tableurs attendent dans cette langue.
        const bool french = Language::instance().code() == "fr";
        std::ofstream file(std::filesystem::path(path), std::ios::binary);
        file << LightPatch::read().sheet(french ? ';' : ',', french ? ',' : '.');
        file.close();
        if (file) ToastSystem::instance().toast(trWith("Patch sheet saved: {}", std::filesystem::path(path).filename().string()), ToastSeverity::Info, 4.0f);
        else ToastSystem::instance().toast(trWith("Cannot write {}", path), ToastSeverity::Error, 6.0f);
    });
}

// ── Bibliothèque ─────────────────────────────────────────────────────────────

void LightsPanel::openLibrary(const std::string& replaced) {
    mReplaced = replaced;
    mOpenLibrary = true;
    mCount = 0;
    mLayout.clear();
    if (const auto* line = LightPatch::now().find(replaced); line && line->known) {
        mChosen = line->profile;
        mMode = line->mode;
        mWords.clear();
        mKind.clear();
    }
}

int LightsPanel::countOf(const light::FixtureProfile& profile) const { return mCount > 0 ? mCount : profile.kind == "matrix" ? 1 : 6; }
std::string LightsPanel::layoutOf(const light::FixtureProfile& profile) const { return !mLayout.empty() ? mLayout : profile.kind == "matrix" ? "wall" : "line"; }

void LightsPanel::addLamps() {
    const auto profile = FixtureLibrary::instance().get(mChosen);
    if (!profile) return;
    if (!mReplaced.empty()) {
        Wanted wanted{{"profile", mChosen}};
        if (!mMode.empty()) wanted.emplace_back("mode", mMode);
        return change(mReplaced, std::move(wanted));
    }
    mHost.later([this, profile, id = mChosen, mode = mMode, count = countOf(*profile), layout = layoutOf(*profile)] {
        auto wanted = profile->model.empty() ? std::string("Lamps") : profile->model;
        for (char& c : wanted) if (c == '.' || c == ':' || c == '/' || c == '#') c = ' ';
        const auto name = Animator::instance()->uniqueNodeName(wanted);
        const auto& stage = Stages::instance().getMix().to;
        nlohmann::json place{{"layout", layout}};
        fillPlace(place, *profile, count, stage ? stage->getName() : std::string());
        const nlohmann::json saved{{"params", {{"profile", id}, {"mode", mode}, {"count", count}, {"layout", layout}, {"facing", place["facing"]}}},
                                   {"settings", {{"position", place["position"]}, {"spacing", place["spacing"]}}}};
        auto steps = std::make_unique<CompoundCommand>(trWith("Add {}", name));
        steps->add(addNode("FixtureNode", name, *mHost.lua, saved));
        CommandManager::instance().execute(std::move(steps));
        if (Animator::instance()->getRegisteredNode(name)) mHost.select(name);
    });
}

void LightsPanel::renderLibrary() {
    static const char* const kTitle = trLater("Lamp Library");
    if (std::exchange(mOpenLibrary, false)) ImGui::OpenPopup(kTitle);
    const float em = ImGui::GetFontSize();
    ImGui::SetNextWindowSize({em * 46.0f, em * 34.0f}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal(trLabel(kTitle), nullptr, 0)) return;
    auto& library = FixtureLibrary::instance();
    library.entries();                                      // la fait lire
    const bool ready = library.isReady();

    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(em * 18.0f);
    ImGui::InputTextWithHint("##words", tr("Search a maker or a model"), &mWords);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(em * 12.0f);
    if (ImGui::BeginCombo("##kind", mKind.empty() ? tr("Every kind") : LightPatch::kindName(mKind))) {
        if (ImGui::Selectable(trLabel("Every kind"), mKind.empty())) mKind.clear();
        for (const auto& kind : light::kindNames())
            if (ImGui::Selectable((std::string(LightPatch::kindName(kind)) + "###" + kind).c_str(), kind == mKind)) mKind = kind;
        ImGui::EndCombo();
    }
    const auto asked = mWords + '\n' + mKind + '\n' + std::to_string(library.version()) + (ready ? "r" : "");
    if (asked != mFoundFor) {
        mFoundFor = asked;
        mFound = library.search(mWords);
        // Les genres et les appareils de BBFx se cherchent aussi par le nom qu'ils portent à l'écran : « lyre », « découpe ».
        if (!mWords.empty() && Language::instance().code() != "en") {
            const std::set<std::string> known = [this] { std::set<std::string> ids; for (const auto& one : mFound) ids.insert(one.id); return ids; }();
            for (const auto& one : library.entries())
                if (!known.contains(one.id) && containsText(one.maker + ' ' + modelText(one.id, one.model) + ' ' + LightPatch::kindName(one.kind), mWords)) mFound.push_back(one);
        }
        if (!mKind.empty()) std::erase_if(mFound, [this](const auto& one) { return one.kind != mKind; });
        if (std::ranges::find(mFound, mChosen, &FixtureLibrary::Entry::id) == mFound.end() && !mFound.empty() && mReplaced.empty()) {
            mChosen = mFound.front().id;
            mMode.clear();
        }
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    if (ready) ImGui::TextDisabled("%s", trCounted(static_cast<long long>(mFound.size()), "%d model", "%d models").c_str());
    else ImGui::TextDisabled("%s", tr("Reading the library..."));

    const float bottom = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
    const float left = ImGui::GetContentRegionAvail().x * 0.52f;
    if (ImGui::BeginChild("##models", {left, -bottom}, ImGuiChildFlags_Borders)) {
        const float line = ImGui::GetTextLineHeight(), high = line * 2.0f + 6.0f;
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(mFound.size()), high + ImGui::GetStyle().ItemSpacing.y);
        while (clipper.Step())
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                const auto& one = mFound[static_cast<std::size_t>(i)];
                const ImVec2 at = ImGui::GetCursorScreenPos();
                if (ImGui::Selectable(("##" + one.id).c_str(), one.id == mChosen, 0, {0.0f, high})) {
                    mChosen = one.id;
                    mMode.clear();
                }
                auto& list = *ImGui::GetWindowDrawList();
                const float room = ImGui::GetContentRegionAvail().x - high - 10.0f;
                drawLamp(list, at, high, one.kind, nullptr, IM_COL32(255, 214, 140, 255));
                list.AddText(at + ImVec2{high + 8.0f, 2.0f}, ImGui::GetColorU32(ImGuiCol_Text), fitText(modelText(one.id, one.model), room).c_str());
                list.AddText(at + ImVec2{high + 8.0f, 3.0f + line}, ImGui::GetColorU32(one.id == mChosen ? ImGuiCol_Text : ImGuiCol_TextDisabled),
                             fitText(one.maker + ", " + LightPatch::kindName(one.kind) + (one.own ? ", " + std::string(tr("yours")) : ""), room).c_str());
            }
        if (ready && mFound.empty()) quietText(tr("No model has this name. Import its file: GDTF, QLC+ or Open Fixture Library"));
    }
    ImGui::EndChild();
    ImGui::SameLine();
    std::shared_ptr<const light::FixtureProfile> profile;
    if (ImGui::BeginChild("##details", {0.0f, -bottom}, ImGuiChildFlags_Borders)) {
        std::string error;
        if (!mChosen.empty()) profile = library.get(mChosen, &error);
        if (!profile) {
            if (!error.empty()) badText(error);
        } else {
            const float size = std::min(em * 9.0f, ImGui::GetContentRegionAvail().x * 0.6f);
            const ImVec2 at = ImGui::GetCursorScreenPos();
            drawLamp(*ImGui::GetWindowDrawList(), at + ImVec2{(ImGui::GetContentRegionAvail().x - size) * 0.5f, 0.0f}, size, profile->kind, profile.get(), IM_COL32(255, 222, 160, 255));
            ImGui::Dummy({1.0f, size + 4.0f});
            ImGui::TextWrapped("%s %s", profile->maker.c_str(), modelText(profile->id, profile->model).c_str());
            std::string facts = LightPatch::kindName(profile->kind);
            if (profile->isMatrix()) facts += ", " + trWith("{} x {} cells", profile->cells.columns, profile->cells.rows);
            facts += ", " + (profile->beam.narrow == profile->beam.wide ? trWith("beam {} degrees", std::format("{:.0f}", profile->beam.wide))
                                                                        : trWith("beam {} to {} degrees", std::format("{:.0f}", profile->beam.narrow), std::format("{:.0f}", profile->beam.wide)));
            if (profile->watts > 0.0f) facts += ", " + powerOf(profile->watts);
            if (profile->weight > 0.0f) facts += ", " + trWith("{} kg", std::format("{:.1f}", profile->weight));
            quietText(facts.c_str());
            if (profile->estimated) quietText(tr("Beam or brightness estimated from its kind: its file does not give them"));
            ImGui::Spacing();
            const auto* mode = light::modeOf(*profile, mMode);
            if (mode && mMode.empty()) mMode = mode->name;
            ImGui::TextUnformatted(tr("Mode"));
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##mode", mode ? modeText(mode->name, mode->footprint()).c_str() : tr("none"))) {
                for (std::size_t i = 0; i < profile->modes.size(); ++i)
                    if (const auto& one = profile->modes[i]; ImGui::Selectable(std::format("{}###mode{}", modeText(one.name, one.footprint()), i).c_str(), &one == mode)) mMode = one.name;
                ImGui::EndCombo();
            }
            if (mReplaced.empty()) {
                ImGui::SetNextItemWidth(em * 8.0f);
                // Tant que rien n'est choisi, ce qui va à ce genre d'appareil : un seul panneau, six lampes en ligne.
                int count = countOf(*profile);
                if (ImGui::InputInt(trLabel("How many"), &count)) mCount = std::clamp(count, 1, FixtureNode::kMostLamps);
                ImGui::SetNextItemWidth(em * 8.0f);
                const auto layout = layoutOf(*profile);
                if (ImGui::BeginCombo(trLabel("Layout"), Language::instance().choiceName("FixtureNode", layout).c_str())) {
                    for (const auto& one : light::layoutNames())
                        if (ImGui::Selectable(Language::instance().choiceLabel("FixtureNode", one).c_str(), one == layout)) mLayout = one;
                    ImGui::EndCombo();
                }
            }
            if (!profile->source.empty()) {
                ImGui::Spacing();
                quietText(LightPatch::sourceText(profile->source).c_str());
            }
        }
    }
    ImGui::EndChild();
    ImGui::BeginDisabled(!profile);
    const auto label = (mReplaced.empty() ? trWith("Add {}", trCounted(profile ? countOf(*profile) : 0, "%d lamp", "%d lamps")) : std::string(tr("Use this model"))) + "###add";
    if (wideButton(label.c_str(), em * 10.0f)) {
        addLamps();
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Cancel")) || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

// ── Fichiers ─────────────────────────────────────────────────────────────────

void LightsPanel::askImport() {
    mHost.later([this] {
        const std::string filter = std::string(tr("Lamps and rigs")) + '\0' + "*.gdtf;*.mvr;*.qxf;*.json" + '\0';
        const auto path = mHost.openFile(filter.c_str(), tr("Choose a lamp file or a rig"));
        if (!path.empty()) importSoon(path);
    });
}

void LightsPanel::importSoon(const std::string& path) { FixtureLibrary::instance().importSoon(path); }

std::string LightsPanel::importNow(const std::string& path) {
    auto& library = FixtureLibrary::instance();
    library.importSoon(path);
    for (;; std::this_thread::sleep_for(std::chrono::milliseconds(5)))
        if (auto done = library.imported()) return take(std::move(*done));
}

std::string LightsPanel::take(FixtureLibrary::Imported done) {
    const auto file = std::filesystem::path(done.path).filename().string();
    if (done.placed.empty() && done.ids.empty()) return trWith("{}: {}", file, done.error.empty() ? tr("nothing to read") : done.error);
    if (!done.error.empty()) ToastSystem::instance().toast(trWith("{}: {}", file, done.error), ToastSeverity::Warning, 8.0f);
    show(Tab::rig);
    mPlaced = std::move(done.placed);
    if (!mPlaced.empty()) {
        mPlacedFile = file;
        mOpenPlaced = true;
        return {};
    }
    openLibrary({});
    mWords.clear();
    mKind.clear();
    mChosen = done.ids.front();
    mMode.clear();
    return {};
}

void LightsPanel::renderPlaced() {
    static const char* const kTitle = trLater("Rig from a File");
    if (std::exchange(mOpenPlaced, false)) ImGui::OpenPopup(kTitle);
    const float em = ImGui::GetFontSize();
    ImGui::SetNextWindowSize({em * 40.0f, em * 28.0f}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal(trLabel(kTitle), nullptr, 0)) return;
    ImGui::TextWrapped("%s", trWith("{} holds {}. They keep their places and their addresses.", mPlacedFile, trCounted(static_cast<long long>(mPlaced.size()), "%d lamp", "%d lamps")).c_str());
    if (static_cast<int>(mPlaced.size()) > FixtureNode::kMostInScene) badText(trWith("A scene holds {} lamps at most: the others stay dark", FixtureNode::kMostInScene));
    if (ImGui::BeginTable("##placed", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY, {0.0f, -ImGui::GetFrameHeightWithSpacing() - 4.0f})) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(trLabel("Name"), ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn(trLabel("Model"), ImGuiTableColumnFlags_WidthStretch, 1.5f);
        ImGui::TableSetupColumn(trLabel("Mode"), ImGuiTableColumnFlags_WidthStretch, 1.8f);
        fixedColumn(trLabel("Address"), em * 6.0f);
        ImGui::TableHeadersRow();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(mPlaced.size()));
        while (clipper.Step())
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                const auto& one = mPlaced[static_cast<std::size_t>(i)];
                const auto known = FixtureLibrary::instance().get(one.profile);
                const auto* mode = known ? light::modeOf(*known, one.mode) : nullptr;
                for (const auto& text : {one.name, known ? known->maker + " " + modelText(known->id, known->model) : one.profile, mode ? modeText(mode->name, mode->footprint()) : one.mode, one.universe > 0 ? std::format("{}.{}", one.universe, one.channel) : std::string()}) {
                    ImGui::TableNextColumn();
                    fittedText(text);
                }
            }
        ImGui::EndTable();
    }
    if (ImGui::Button(trLabel("Add this rig"))) {
        mHost.later([this] { placeRig(); });
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Cancel"))) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

int LightsPanel::placeRig() {
    const auto placed = std::exchange(mPlaced, {});
    if (placed.empty()) return 0;
    const auto turned = [](const Ogre::Vector3& degrees) {      // comme FixtureNode
        return Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
             * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z);
    };
    auto all = std::make_unique<CompoundCommand>(trWith("Add the rig {}", mPlacedFile));
    std::set<std::string> taken;
    int nodes = 0;
    for (std::size_t i = 0; i < placed.size();) {
        const auto& first = placed[i];
        const auto profile = FixtureLibrary::instance().get(first.profile);
        const auto* mode = profile ? light::modeOf(*profile, first.mode) : nullptr;
        // Les voisins de la même rangée font un seul groupe : même modèle, même sens, même pas, adresses à la suite.
        std::size_t next = i + 1;
        Ogre::Vector3 step = Ogre::Vector3::ZERO;
        float spacing = 1.0f;                               // sous 0 : numérotés de droite à gauche
        while (next < placed.size() && next - i < static_cast<std::size_t>(FixtureNode::kMostLamps)) {
            const auto& one = placed[next];
            const auto& before = placed[next - 1];
            if (one.profile != first.profile || one.mode != first.mode || !one.turn.positionEquals(first.turn, 0.05f)) break;
            const auto way = one.place - before.place;
            if (next == i + 1) {
                step = way;
                const float along = (turned(first.turn) * Ogre::Vector3::UNIT_X).dotProduct(step.normalisedCopy());
                if (step.length() < 1.0f || step.length() > 200.0f || std::abs(along) < 0.9995f) break;
                spacing = std::copysign(step.length(), along) / light::kMetre;
            } else if (!way.positionEquals(step, 0.5f)) break;
            if ((first.universe > 0) != (one.universe > 0)) break;
            if (first.universe > 0) {
                if (!mode) break;
                const auto wanted = light::addressOf(*mode, static_cast<int>(next - i), {first.universe, first.channel});
                if (wanted.universe != one.universe || wanted.channel != one.channel) break;
            }
            ++next;
        }
        const auto count = static_cast<int>(next - i);
        auto name = first.name.empty() ? std::string("Lamp") : first.name;
        if (count > 1) while (name.size() > 1 && (std::isdigit(static_cast<unsigned char>(name.back())) || name.back() == ' ' || name.back() == '_' || name.back() == '-')) name.pop_back();
        for (char& c : name) if (c == '.' || c == ':' || c == '/' || c == '#') c = ' ';
        const auto root = Animator::instance()->uniqueNodeName(name);
        auto unique = root;
        for (int n = 2; !taken.insert(unique).second || (n > 2 && Animator::instance()->getRegisteredNode(unique)); ++n) unique = std::format("{}_{}", root, n);
        const auto middle = (first.place + placed[next - 1].place) * 0.5f;
        nlohmann::json saved = {{"params", {{"profile", first.profile}, {"mode", first.mode}, {"count", count}, {"layout", "line"}, {"facing", "down"},
                                            {"universe", std::max(first.universe, 1)}, {"channel", first.universe > 0 ? std::clamp(first.channel, 0, 512) : 0}}},
                                {"settings", {{"position", {middle.x, middle.y, middle.z}}, {"rotation", {first.turn.x, first.turn.y, first.turn.z}},
                                              {"spacing", count > 1 ? spacing : 1.0f}}}};
        all->add(addNode("FixtureNode", unique, *mHost.lua, std::move(saved)));
        ++nodes;
        i = next;
    }
    CommandManager::instance().execute(std::move(all));
    ToastSystem::instance().toast(trWith("{} added, in {}", trCounted(static_cast<long long>(placed.size()), "%d lamp", "%d lamps"), trCounted(nodes, "%d group", "%d groups")), ToastSeverity::Info, 5.0f);
    return nodes;
}

// ── Carte DMX ────────────────────────────────────────────────────────────────

static std::string universeName(int universe) {
    const auto& notes = LightRig::instance().universes;
    const auto note = notes.find(universe);
    const auto number = trWith("Universe {}", universe);
    return note == notes.end() || note->second.name.empty() ? number : trWith("{}: {}", number, note->second.name);
}

void LightsPanel::renderMap() {
    auto& universes = DmxUniverses::instance();
    auto& receiver = DmxReceiver::instance();
    const auto& patch = LightPatch::now();
    std::set<int> known(patch.universes.begin(), patch.universes.end());
    for (const int one : universes.used()) known.insert(one);
    known.insert(1);
    const float em = ImGui::GetFontSize();

    static constexpr const char* kSources[] = {trLater("Sent"), trLater("Received by Art-Net"), trLater("Received by sACN")};
    ImGui::SetNextItemWidth(em * 11.0f);
    if (ImGui::BeginCombo("##source", tr(kSources[mSource]))) {
        for (int i = 0; i < 3; ++i) if (ImGui::Selectable(trLabel(kSources[i]), i == mSource)) mSource = i;
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    int& shown = mSource ? mHeard : mUniverse;
    const int low = mSource == 1 ? 0 : 1;
    if (ImGui::ArrowButton("##before", ImGuiDir_Left)) shown = std::max(shown - 1, low);
    ImGui::SameLine(0.0f, 2.0f);
    if (ImGui::ArrowButton("##after", ImGuiDir_Right)) shown = std::min(shown + 1, 63999);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(em * 14.0f);
    if (mSource) {
        if (ImGui::InputInt(trLabel("Universe"), &shown, 0)) shown = std::clamp(shown, low, 63999);
    } else if (ImGui::BeginCombo("##universe", universeName(shown).c_str())) {
        for (const int one : known) if (ImGui::Selectable((universeName(one) + std::format("###u{}", one)).c_str(), one == shown)) shown = one;
        ImGui::EndCombo();
    }

    light::Universe values{};
    std::array<LightPatch::Cell, 512> cells;
    static std::array<std::string, 512> others;             // ce qui est écrit par un nœud sans fiche ; relu quatre fois par seconde
    static int othersOf = 0;
    static double othersAt = -1.0;
    if (mSource) {
        const char* protocol = mSource == 1 ? "artnet" : "sacn";
        receiver.listen(protocol, shown);
        const auto got = receiver.get(protocol, shown);
        if (got) values = *got;
        std::string from;
        for (const auto& one : receiver.sources()) if (one.protocol == protocol && one.universe == shown) from += (from.empty() ? "" : ", ") + (one.name.empty() ? one.address : one.name + " (" + one.address + ")");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        if (const auto problem = receiver.problem(protocol); !problem.empty()) badText(problem);
        else if (got) ImGui::TextColored(kGood, "%s", from.empty() ? tr("Something arrives") : trWith("From {}", from).c_str());
        else ImGui::TextDisabled("%s", tr("Nothing arrives on this universe"));
    } else {
        values = universes.shown(shown);
        cells = patch.cellsOf(shown);
        if (const double now = ImGui::GetTime(); othersOf != shown || now - othersAt > 0.25 || now < othersAt) {
            othersOf = shown;
            othersAt = now;
            for (int i = 0; i < 512; ++i) others[static_cast<std::size_t>(i)] = cells[static_cast<std::size_t>(i)].line < 0 ? universes.ownerOf(shown, i + 1) : std::string();
        }
        int busy = 0;
        for (std::size_t i = 0; i < 512; ++i) busy += cells[i].line >= 0 || !others[i].empty();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", trWith("{} channels used out of 512", busy).c_str());
        if (!Desk::instance().isSending()) {
            sameLineIfFits(ImGui::CalcTextSize(tr("Nothing leaves: sending is off")).x);
            ImGui::TextColored(kBad, "%s", tr("Nothing leaves: sending is off"));
        }
    }

    // La grille : seize rangées de trente-deux canaux.
    const float legend = mSource ? 0.0f : ImGui::GetTextLineHeightWithSpacing() * 2.0f;
    const float number = ImGui::CalcTextSize("481").x + 8.0f;
    const ImVec2 room = ImGui::GetContentRegionAvail();
    const float wide = std::max(std::floor((room.x - number) / static_cast<float>(kColumns)), 9.0f);
    const float high = std::clamp(std::floor((room.y - legend - 4.0f) / static_cast<float>(kRows)), 12.0f, 34.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 grid = origin + ImVec2{number, 0.0f};
    ImGui::SetCursorScreenPos(grid);
    const bool clicked = ImGui::InvisibleButton("##grid", {wide * kColumns, high * kRows});
    auto& list = *ImGui::GetWindowDrawList();
    int hovered = -1;
    if (ImGui::IsItemHovered()) {
        const ImVec2 mouse = ImGui::GetMousePos();
        const int column = std::clamp(static_cast<int>((mouse.x - grid.x) / wide), 0, kColumns - 1), row = std::clamp(static_cast<int>((mouse.y - grid.y) / high), 0, kRows - 1);
        hovered = row * kColumns + column;
    }
    const auto chosen = mHost.selected ? mHost.selected() : std::string();
    const float tiny = std::min(ImGui::GetFontSize() * 0.86f, wide / 1.9f);
    const bool readable = tiny >= 7.0f;
    if (readable) ImGui::PushFont(nullptr, tiny);
    for (int row = 0; row < kRows; ++row)
        list.AddText(nullptr, em * 0.8f, origin + ImVec2{0.0f, static_cast<float>(row) * high + (high - em * 0.8f) * 0.5f}, ImGui::GetColorU32(ImGuiCol_TextDisabled), std::to_string(row * kColumns + 1).c_str());
    for (int i = 0; i < 512; ++i) {
        const auto& cell = cells[static_cast<std::size_t>(i)];
        const int value = values[static_cast<std::size_t>(i)];
        const ImVec2 from = grid + ImVec2{static_cast<float>(i % kColumns) * wide, static_cast<float>(i / kColumns) * high}, to = from + ImVec2{wide - 1.0f, high - 1.0f};
        const auto* line = cell.line >= 0 ? &patch.lines[static_cast<std::size_t>(cell.line)] : nullptr;
        const bool other = !mSource && !line && !others[static_cast<std::size_t>(i)].empty();
        const ImU32 back = line ? colorOf(line->rank, 0.3f) : other ? IM_COL32(62, 66, 76, 255) : IM_COL32(26, 28, 33, 255);
        list.AddRectFilled(from, to, back);
        if (value > 0) {
            const float part = std::max(static_cast<float>(value) / 255.0f * (high - 1.0f), 1.5f);
            list.AddRectFilled({from.x, to.y - part}, to, line ? colorOf(line->rank, 0.82f) : IM_COL32(120, 150, 190, 255));
        }
        // Un trait clair où commence un appareil : le bloc se lit d'un coup d'œil.
        if (line && cell.channel == 0) list.AddRectFilled(from, {from.x + 2.0f, to.y}, colorOf(line->rank, 1.0f));
        if (readable && value > 0) {
            const auto text = std::to_string(value);
            const auto size = ImGui::CalcTextSize(text.c_str());
            list.AddText({from.x + (wide - size.x) * 0.5f, from.y + (high - size.y) * 0.5f}, value > 150 ? IM_COL32(10, 10, 14, 255) : IM_COL32(245, 245, 250, 255), text.c_str());
        }
        if (cell.twice) list.AddRect(from, to, ImGui::GetColorU32(kClash), 0.0f, 0, 2.0f);
        if (line && line->name == chosen) list.AddRectFilled({from.x, to.y - 2.0f}, to, IM_COL32(255, 255, 255, 220));
        if (i == hovered) list.AddRect(from, to, IM_COL32(255, 255, 255, 255), 0.0f, 0, 1.5f);
    }
    if (readable) ImGui::PopFont();
    if (hovered >= 0) {
        const auto& cell = cells[static_cast<std::size_t>(hovered)];
        const int value = values[static_cast<std::size_t>(hovered)];
        std::string tip = trWith("{}.{}: {} of 255", shown, hovered + 1, value);
        std::string owner;
        if (cell.line >= 0) {
            const auto& line = patch.lines[static_cast<std::size_t>(cell.line)];
            owner = line.name;
            tip += "\n" + trWith("{}, lamp {} of {}", line.name, cell.lamp + 1, line.count);
            if (const auto* node = dynamic_cast<FixtureNode*>(Animator::instance()->getRegisteredNode(line.name))) {
                const auto names = LightPatch::channelNames(node->getMode());
                if (cell.channel < static_cast<int>(names.size())) tip += "\n" + names[static_cast<std::size_t>(cell.channel)];
            }
        } else if (!mSource) owner = others[static_cast<std::size_t>(hovered)];
        if (cell.line < 0 && !owner.empty()) tip += "\n" + owner;
        if (!mSource && cell.line < 0 && owner.empty() && value > 0) tip += "\n" + std::string(tr("No lamp is here any more: the value stays, so that nothing moves"));
        ImGui::SetTooltip("%s", tip.c_str());
        if (clicked && !owner.empty() && mHost.select) mHost.select(owner);
    }

    // Qui est qui, et le même choix qu'un clic dans la grille.
    if (mSource) return;
    bool any = false;
    for (std::size_t i = 0; i < patch.lines.size(); ++i) {
        const auto& line = patch.lines[i];
        if (std::ranges::none_of(cells, [&](const auto& cell) { return cell.line == static_cast<int>(i); })) continue;
        const float width = em + 6.0f + ImGui::CalcTextSize(line.name.c_str()).x;
        if (any) sameLineIfFits(width);
        any = true;
        ImGui::PushID(line.name.c_str());
        const ImVec2 at = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##legend", {width, em + 2.0f})) mHost.select(line.name);
        list.AddRectFilled(at + ImVec2{0.0f, 2.0f}, at + ImVec2{em - 2.0f, em}, colorOf(line.rank));
        list.AddText(at + ImVec2{em + 3.0f, 0.0f}, ImGui::GetColorU32(ImGui::IsItemHovered() || line.name == chosen ? ImGuiCol_Text : ImGuiCol_TextDisabled), line.name.c_str());
        ImGui::PopID();
    }
}

// ── Boîtiers ─────────────────────────────────────────────────────────────────

static constexpr const char* kExample = "2.0.0.20";         // les adresses que la norme Art-Net donne aux boîtiers

void LightsPanel::setRoutes(std::vector<Route> routes) {
    // Le projet retient par où ses univers partent d'habitude, jamais l'adresse : elle est à ce PC.
    auto& notes = LightRig::instance().universes;
    const auto used = LightPatch::now().universes;
    for (const auto& route : routes)
        if (std::ranges::find(used, route.universe) != used.end()) {
            auto& note = notes[route.universe];
            note.protocol = route.protocol;
            note.remote = route.remote;
        }
    auto settings = SettingsManager::instance().get();
    settings.lightRoutes = routes;
    SettingsManager::instance().set(settings);
    SettingsManager::instance().save();
    DmxUniverses::instance().setRoutes(std::move(routes));
}

/// Une route neuve pour cet univers : là où le projet le voyait partir, sinon au même rang.
static Route newRoute(int universe) {
    Route route;
    route.universe = universe;
    const auto& notes = LightRig::instance().universes;
    const auto note = notes.find(universe);
    if (note != notes.end()) route.protocol = note->second.protocol;
    route.remote = note != notes.end() && note->second.remote >= 0 ? note->second.remote : route.protocol == "sacn" ? universe : universe - 1;
    return route;
}

/// La ligne qu'ajoute « Add a box » : un univers du projet qui n'en a pas, sinon le même que la dernière, pour un second boîtier.
static Route nextRoute(const std::vector<Route>& routes) {
    const auto has = [&](int universe) { return std::ranges::any_of(routes, [&](const Route& route) { return route.universe == universe; }); };
    const auto& patch = LightPatch::now();
    for (const int universe : patch.unrouted()) if (!has(universe)) return newRoute(universe);
    if (!patch.universes.empty() && !routes.empty()) {
        Route again;
        again.universe = routes.back().universe;
        again.protocol = routes.back().protocol;
        again.remote = routes.back().remote;
        return again;
    }
    int universe = 1;
    while (has(universe)) ++universe;
    return newRoute(universe);
}

void LightsPanel::lookAround() {
    const double now = ImGui::GetTime();
    if (mLookedAt >= 0.0 && now >= mLookedAt && now - mLookedAt < 2.0) return;
    mLookedAt = now;
    mPlaces.clear();
    mCards = light::networkCards();
    // Les vraies prises d'abord : celles des machines virtuelles, parfois une dizaine, ne mènent à aucun boîtier.
    std::ranges::stable_partition(mCards, [](const light::NetworkCard& card) {
        return std::ranges::none_of(std::to_array<std::string_view>({"vEthernet", "docker", "veth", "br-", "virbr"}), [&](std::string_view start) { return card.name.starts_with(start); });
    });
    constexpr std::size_t kShown = 4;
    mCardNames.clear();
    mAllCards.clear();
    for (std::size_t i = 0; i < mCards.size(); ++i) {
        const auto said = light::Endpoint{mCards[i].ip, 0}.address() + " (" + mCards[i].name + ")";
        mAllCards += (i ? "\n" : "") + said;
        if (i < kShown) mCardNames += (i ? ", " : "") + said;
    }
    if (mCards.size() > kShown) mCardNames += ", " + trWith("and {} more", mCards.size() - kShown);
}

LightsPanel::Place LightsPanel::placeOf(const std::string& address) {
    const auto [at, isNew] = mPlaces.try_emplace(address, Place::none);
    if (!isNew || address.empty()) return at->second;
    const auto to = light::readEndpoint(address, 6454);
    at->second = !to ? Place::wrong : light::isBroadcast(to->ip) ? Place::everyone : to->isGroup() || to->isHere() || light::isNear(to->ip, mCards) ? Place::reached : Place::elsewhere;
    return at->second;
}

void LightsPanel::renderBoxes() {
    auto routes = DmxUniverses::instance().routes();
    bool changed = false;
    lookAround();
    quietText(tr("Where the lamps listen: a box that turns the network into DMX cables, or a lamp that takes the network itself, like the EREIMUL PSX9. One line for each. This PC keeps them, the project does not."));
    if (mCardNames.empty()) badText(tr("This PC has no network: plug the cable in"));
    else {
        ImGui::TextWrapped("%s", trWith("This PC: {}", mCardNames).c_str());
        ImGui::SetItemTooltip("%s", mAllCards.c_str());
    }

    // Un univers du projet qui ne part nulle part. Celui qui a déjà une ligne, éteinte ou sans adresse, n'en attend pas une seconde.
    std::vector<int> alone, unfilled;
    for (const int universe : LightPatch::now().unrouted())
        (std::ranges::none_of(routes, [&](const Route& route) { return route.universe == universe; }) ? alone : unfilled).push_back(universe);
    if (unfilled.size() == 1) ImGui::TextColored(kBad, "%s", trWith("{} goes to no box: fill in its line below", universeName(unfilled.front())).c_str());
    else if (!unfilled.empty()) badText(trWith("Universes {} go to no box: fill in their lines below", LightPatch::rangesOf(unfilled)));
    if (alone.size() > 2) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(kBad, "%s", trWith("Universes that go to no box: {}", LightPatch::rangesOf(alone)).c_str());
        sameLineIfFits(trLabel("Choose their box"));
        if (ImGui::Button(trLabel("Choose their box"))) askSeveral(routes, alone);
        alone.clear();
    }
    for (const int universe : alone) {
        ImGui::PushID(universe);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(kBad, "%s", trWith("{} goes to no box", universeName(universe)).c_str());
        sameLineIfFits(trLabel("Choose its box"));
        if (ImGui::Button(trLabel("Choose its box"))) {
            routes.push_back(newRoute(universe));
            changed = true;
        }
        ImGui::PopID();
    }

    // Dans une fenêtre étroite, le tableau défile de côté : aucune colonne n'y disparaît.
    const float em = ImGui::GetFontSize(), room = ImGui::GetContentRegionAvail().x, least = em * 60.0f;
    const float tall = (ImGui::GetFrameHeight() + ImGui::GetStyle().CellPadding.y * 2.0f) * static_cast<float>(routes.size()) + ImGui::GetTextLineHeight() + ImGui::GetStyle().CellPadding.y * 2.0f + 2.0f;
    static constexpr auto kTable = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp;
    const bool narrow = room < least;
    if (!routes.empty() && ImGui::BeginTable("##routes", 10, narrow ? kTable | ImGuiTableFlags_ScrollX : kTable, {0.0f, narrow ? tall + ImGui::GetStyle().ScrollbarSize : 0.0f}, narrow ? least : 0.0f)) {
        ImGui::TableSetupColumn("##on", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFrameHeight());
        fixedColumn(trLabel("Universe"), em * 3.4f);
        ImGui::TableSetupColumn(trLabel("Name"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
        fixedColumn(trLabel("Protocol"), em * 5.2f);
        fixedColumn(trLabel("Address"), std::max(em * 8.6f, wideEnough(tr("the whole network"), 0.0f)));
        fixedColumn(trLabel("Box universe"), em * 4.0f);
        fixedColumn(trLabel("Priority"), em * 3.4f);
        fixedColumn(trLabel("Together"), em * 3.0f);
        fixedColumn(trLabel("State"), std::max(em * 5.0f, ImGui::CalcTextSize(tr("other network")).x));
        ImGui::TableSetupColumn("##remove", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFrameHeight());
        ImGui::TableHeadersRow();
        const auto sent = DmxUniverses::instance().sent();
        Goals goals;
        for (const auto& route : routes) if (LightPatch::leaves(route)) ++goals[{route.protocol, route.address, route.remote}];
        for (std::size_t i = 0; i < routes.size(); ++i) renderRoute(routes[i], static_cast<int>(i), i < sent.size() ? sent[i] : DmxUniverses::Sent{}, goals, changed);
        ImGui::EndTable();
        std::erase_if(routes, [](const Route& route) { return route.universe < 1; });       // croix cliquée
    }

    if (ImGui::Button(trLabel("Add a box"))) {
        routes.push_back(nextRoute(routes));
        changed = true;
    }
    ImGui::SetItemTooltip("%s", tr("Another box on the same universe keeps the same number: two PSX9 at channels 1 and 226, for example"));
    sameLineIfFits(trLabel("Add several universes"));
    if (ImGui::Button(trLabel("Add several universes"))) askSeveral(routes, alone);
    ImGui::SetItemTooltip("%s", tr("For a box that plays several universes: they follow each other"));
    renderSeveral(routes, changed);
    sameLineIfFits(trLabel("Look for boxes"));
    if (ImGui::Button(trLabel("Look for boxes"))) {
        DmxReceiver::instance().search();
        mAskedAt = ImGui::GetTime();
    }
    ImGui::SetItemTooltip("%s", tr("Asks the network which Art-Net boxes are there. Nothing lights up"));
    renderFound(routes, changed);
    ImGui::Spacing();
    renderHeard();
    if (changed) setRoutes(std::move(routes));
}

/// Prépare la question « plusieurs univers vers un boîtier » : les premiers sans boîtier, ou la suite de ceux qui en ont un.
void LightsPanel::askSeveral(const std::vector<Route>& routes, const std::vector<int>& alone) {
    int after = 1;
    for (const auto& route : routes) after = std::max(after, route.universe + 1);
    mSeveral = newRoute(alone.empty() ? after : alone.front());
    if (!routes.empty()) {
        mSeveral.protocol = routes.back().protocol;
        mSeveral.address = routes.back().address;
        mSeveral.remote = mSeveral.protocol == "sacn" ? mSeveral.universe : mSeveral.universe - 1;
    }
    mSeveralCount = 1;
    while (static_cast<std::size_t>(mSeveralCount) < alone.size() && alone[static_cast<std::size_t>(mSeveralCount)] == mSeveral.universe + mSeveralCount) ++mSeveralCount;
    if (alone.empty()) mSeveralCount = 4;                   // le nombre de sorties d'un boîtier courant
    mOpenSeveral = true;
}

void LightsPanel::renderSeveral(std::vector<Route>& routes, bool& changed) {
    if (std::exchange(mOpenSeveral, false)) ImGui::OpenPopup("##several");
    if (!ImGui::BeginPopup("##several")) return;
    const float em = ImGui::GetFontSize();
    const auto number = [&](const char* label, int& value, int low, int most) {
        ImGui::SetNextItemWidth(em * 8.0f);
        if (ImGui::InputInt(label, &value)) value = std::clamp(value, low, most);
    };
    const bool grouped = mSeveral.protocol == "sacn";
    number(trLabel("First universe"), mSeveral.universe, 1, 63999);
    number(trLabel("How many"), mSeveralCount, 1, 256);
    ImGui::SetNextItemWidth(em * 8.0f);
    if (ImGui::BeginCombo(trLabel("Protocol"), grouped ? "sACN" : "Art-Net")) {
        if (ImGui::Selectable("Art-Net", !grouped) && grouped) {
            mSeveral.protocol = "artnet";
            mSeveral.remote = std::max(mSeveral.remote - 1, 0);
        }
        if (ImGui::Selectable("sACN", grouped) && !grouped) {
            mSeveral.protocol = "sacn";
            ++mSeveral.remote;
        }
        ImGui::EndCombo();
    }
    ImGui::SetNextItemWidth(em * 11.0f);
    ImGui::InputTextWithHint(trLabel("Address"), grouped ? tr("the whole network") : kExample, &mSeveral.address);
    number(trLabel("First universe of the box"), mSeveral.remote, grouped ? 1 : 0, grouped ? 63999 : 32767);
    ImGui::Separator();
    if (ImGui::Button((trWith("Add {}", trCounted(mSeveralCount, "%d universe", "%d universes")) + "###several").c_str())) {
        std::erase_if(mSeveral.address, [](unsigned char c) { return std::isspace(c) != 0; });
        for (int i = 0; i < mSeveralCount; ++i) {
            auto route = mSeveral;
            route.universe += i;
            route.remote += i;
            if (route.universe > 63999 || route.remote > (route.protocol == "sacn" ? 63999 : 32767)) break;
            // Une ligne restée sans adresse, ou la même : elle prend celle-ci, sans se doubler.
            std::erase_if(routes, [&](const Route& one) { return one.universe == route.universe && ((one.address.empty() && one.protocol != "sacn") || (one.protocol == route.protocol && one.address == route.address)); });
            routes.push_back(route);
        }
        std::ranges::stable_sort(routes, {}, &Route::universe);
        changed = true;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Cancel"))) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

void LightsPanel::renderRoute(Route& route, int row, const DmxUniverses::Sent& state, const Goals& goals, bool& changed) {
    const bool grouped = route.protocol == "sacn";
    ImGui::PushID(row);
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    changed |= ImGui::Checkbox("##on", &route.enabled);
    ImGui::SetItemTooltip("%s", tr("Off: nothing goes to this box"));
    const auto number = [&](const char* id, int& value, int low, int most) {
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-1.0f);
        changed |= mField.number(id, value, low, most);
    };
    number("##universe", route.universe, 1, 63999);

    ImGui::TableNextColumn();
    const auto& notes = LightRig::instance().universes;
    const auto note = notes.find(route.universe);
    const auto before = note == notes.end() ? std::string() : note->second.name;
    auto name = before;
    ImGui::SetNextItemWidth(-1.0f);
    if (mField.text("##name", tr("Front truss"), name)) {
        const auto put = [universe = route.universe](const std::string& text) { return [universe, text] { LightRig::instance().universes[universe].name = text; }; };
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Name of a universe"), put(name), put(before)));
    }

    ImGui::TableNextColumn();
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##protocol", grouped ? "sACN" : "Art-Net")) {
        if (ImGui::Selectable("Art-Net", !grouped) && grouped) {
            route.protocol = "artnet";
            route.remote = std::clamp(route.remote - 1, 0, 32767);
            changed = true;
        }
        if (ImGui::Selectable("sACN", grouped) && !grouped) {
            route.protocol = "sacn";
            route.remote = std::clamp(route.remote + 1, 1, 63999);
            changed = true;
        }
        ImGui::EndCombo();
    }

    ImGui::TableNextColumn();
    const auto place = placeOf(route.address);
    const bool wrong = place == Place::wrong, wide = place == Place::everyone, bad = wrong || wide || (route.address.empty() && !grouped);
    ImGui::SetNextItemWidth(-1.0f);
    if (bad) ImGui::PushStyleColor(ImGuiCol_FrameBg, {0.42f, 0.16f, 0.08f, 1.0f});
    if (mField.text("##address", grouped ? tr("the whole network") : kExample, route.address)) {
        std::erase_if(route.address, [](unsigned char c) { return std::isspace(c) != 0; });
        changed = true;
    }
    if (bad) ImGui::PopStyleColor();
    ImGui::SetItemTooltip("%s", wrong ? tr("This is not an address. It looks like 192.168.1.20") : wide ? tr("This address reaches every device of the network: give the one of the box")
                                : grouped ? tr("Empty: sACN sends to the group of the universe, and every box that wants it listens") : tr("The address shown on the screen of the box"));

    number("##remote", route.remote, grouped ? 1 : 0, grouped ? 63999 : 32767);
    ImGui::SetItemTooltip("%s", grouped ? tr("The universe the box plays, from 1") : tr("The universe the box plays. Art-Net counts from 0"));
    if (grouped) number("##priority", route.priority, 0, 200);
    else {
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("-");
    }
    if (grouped) ImGui::SetItemTooltip("%s", tr("When two desks drive the same lamps, the highest wins. 100 is usual"));
    ImGui::TableNextColumn();
    changed |= ImGui::Checkbox("##sync", &route.sync);
    ImGui::SetItemTooltip("%s", tr("Every universe of this box changes at the same instant. Leave it off if the lamps freeze"));

    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    const auto same = LightPatch::leaves(route) ? goals.find({route.protocol, route.address, route.remote}) : goals.end();
    if (same != goals.end() && same->second > 1) {
        ImGui::TextColored(kClash, "%s", tr("twice"));
        ImGui::SetItemTooltip("%s", tr("Two universes go to the same place: the lamps would hesitate between them"));
    } else if (!state.error.empty()) {
        ImGui::TextColored(kBad, "%s", tr("error"));
        ImGui::SetItemTooltip("%s", tr(state.error).c_str());
    } else if (route.enabled && place == Place::elsewhere) {
        ImGui::TextColored(kBad, "%s", tr("other network"));
        ImGui::SetItemTooltip("%s", mCardNames.empty() ? tr("This PC has no network: plug the cable in")
                                    : trWith("This PC is {}: it does not share a network with this box. Give one of them an address that starts like the other", mCardNames).c_str());
    } else if (state.age >= 0.0 && state.age < 3.0) {
        ImGui::TextColored(kGood, "%s", trWith("{} / s", std::format("{:.0f}", state.perSecond)).c_str());
        ImGui::SetItemTooltip("%s", tr("Frames sent each second: up to 40 while the lamps change, 1 when they do not. No box says whether it received them"));
    } else ImGui::TextDisabled("%s", tr("silent"));
    ImGui::TableNextColumn();
    if (ImGui::Button("X", {ImGui::GetFrameHeight(), 0.0f})) {
        route.universe = 0;
        changed = true;
    }
    ImGui::SetItemTooltip("%s", tr("Forget this box"));
    ImGui::PopID();
}

/// Donne une ligne à cette sortie d'un boîtier trouvé, ou au boîtier lui-même s'il n'en annonce aucune.
static void giveLine(std::vector<Route>& routes, const std::string& address, std::optional<int> output) {
    const auto find = [&](bool isFree, bool sameOutput) {
        return std::ranges::find_if(routes, [&](const Route& r) { return r.protocol != "sacn" && r.address.empty() == isFree && (!sameOutput || r.remote == *output); });
    };
    // La ligne qui attend cette sortie ; sinon l'univers d'un boîtier qui la joue déjà (adresses 1 et 226) ; sinon la première qui attend.
    auto waiting = output ? find(true, true) : find(true, false);
    const auto twin = output ? find(false, true) : routes.end();
    if (waiting == routes.end() && twin == routes.end()) waiting = find(true, false);
    if (waiting == routes.end()) {
        auto route = twin != routes.end() ? *twin : nextRoute(routes);
        route.protocol = "artnet";
        route.enabled = true;
        routes.push_back(std::move(route));
        waiting = std::prev(routes.end());
    }
    waiting->address = address;
    if (output) waiting->remote = *output;
}

void LightsPanel::renderFound(std::vector<Route>& routes, bool& changed) {
    const auto nodes = DmxReceiver::instance().nodes();
    if (nodes.empty()) {
        if (mAskedAt < 0.0) return;
        if (ImGui::GetTime() - mAskedAt < 4.0) return quietText(tr("Asking the network..."));
        if (const auto problem = DmxReceiver::instance().problem("artnet"); !problem.empty()) badText(problem);
        quietText(tr("No box answered. A box only hears this PC when both addresses start alike. An EREIMUL PSX9 leaves the factory in 2.x.x.x, mask 255.0.0.0: "
                     "give this PC 2.0.0.1 with the same mask, or set the box by hand in Network > IP address. The firewall of this PC can also hold the answers back."));
        return;
    }
    if (!ImGui::BeginTable("##found", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp)) return;
    for (const char* title : {trLater("Found on the network"), trLater("Address"), trLater("Plays universes")}) ImGui::TableSetupColumn(trLabel(title));
    ImGui::TableSetupColumn("##use", ImGuiTableColumnFlags_WidthFixed, std::max(wideEnough(tr("Use it"), 0.0f), wideEnough(tr("In use"), 0.0f)));
    ImGui::TableHeadersRow();
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto& node = nodes[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(node.name.empty() ? node.longName.c_str() : node.name.c_str());
        if (!node.longName.empty() || !node.report.empty()) ImGui::SetItemTooltip("%s\n%s", node.longName.c_str(), node.report.c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(node.address.c_str());
        ImGui::TableNextColumn();
        std::string outputs;
        for (const int one : node.outputs) outputs += (outputs.empty() ? "" : ", ") + std::to_string(one);
        if (node.style != 0) ImGui::TextUnformatted(node.style == 1 ? tr("a lighting desk") : tr("another program"));
        else if (!outputs.empty()) ImGui::TextUnformatted(outputs.c_str());
        else {
            ImGui::TextUnformatted(tr("does not say"));
            ImGui::SetItemTooltip("%s", tr("Take it, then write in its line the universe shown on its screen"));
        }
        ImGui::TableNextColumn();
        const auto isTaken = [&](std::optional<int> output) {
            return std::ranges::any_of(routes, [&](const Route& r) { return r.protocol != "sacn" && r.address == node.address && (!output || r.remote == *output); });
        };
        const bool all = node.outputs.empty() ? isTaken({}) : std::ranges::all_of(node.outputs, [&](int one) { return isTaken(one); });
        ImGui::BeginDisabled(all);
        if (ImGui::Button((std::string(tr(all ? "In use" : "Use it")) + "###use").c_str())) {
            if (node.outputs.empty()) giveLine(routes, node.address, {});
            for (const int output : node.outputs) if (!isTaken(output)) giveLine(routes, node.address, output);
            changed = true;
        }
        ImGui::EndDisabled();
        ImGui::PopID();
    }
    ImGui::EndTable();
}

void LightsPanel::renderHeard() {
    auto& receiver = DmxReceiver::instance();
    ImGui::Checkbox(trLabel("Listen to what arrives"), &mListening);
    ImGui::SetItemTooltip("%s", tr("Lighting desks and programs that send to this PC. Windows may ask to open the network"));
    DmxTapeBar::render(*mHost.lua, mListening, mHost.later, mHost.select);
    if (!mListening) return;
    for (const char* protocol : {"artnet", "sacn"}) receiver.listen(protocol, DmxReceiver::kEvery);
    std::set<int> followed{1};
    for (const auto& route : DmxUniverses::instance().routes()) if (route.protocol == "sacn") followed.insert(route.remote);
    for (const int universe : followed) receiver.listen("sacn", universe);
    for (const char* protocol : {"artnet", "sacn"}) if (const auto problem = receiver.problem(protocol); !problem.empty()) badText(problem);
    const auto sources = receiver.sources();
    if (sources.empty()) {
        ImGui::TextDisabled("%s", tr("Nothing arrives yet"));
        return;
    }
    if (!ImGui::BeginTable("##heard", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp)) return;
    for (const char* title : {trLater("Source"), trLater("Address"), trLater("Protocol"), trLater("Universe"), trLater("Priority")}) ImGui::TableSetupColumn(trLabel(title));
    ImGui::TableHeadersRow();
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& one = sources[i];
        const bool grouped = one.protocol == "sacn";
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Selectable(((one.name.empty() ? one.address : one.name) + std::format("###s{}", i)).c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
            mSource = grouped ? 2 : 1;                      // ses valeurs, sur la carte
            mHeard = one.universe;
            show(Tab::map);
        }
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(one.address.c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(grouped ? "sACN" : "Art-Net");
        ImGui::TableNextColumn();
        ImGui::Text("%d", one.universe);
        ImGui::TableNextColumn();
        if (grouped) ImGui::Text("%d", one.priority);
        else ImGui::TextDisabled("-");
    }
    ImGui::EndTable();
}

} // namespace bbfx
