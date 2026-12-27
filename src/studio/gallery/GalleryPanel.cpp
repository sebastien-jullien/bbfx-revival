#include "GalleryPanel.h"

#include "../panels/PanelText.h"
#include "../../core/Version.h"

#include <imgui_stdlib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace bbfx {

namespace {

constexpr ImU32 kAccent = IM_COL32(0, 229, 229, 255);
constexpr ImU32 kQuiet = IM_COL32(150, 156, 164, 255);

/// Les familles d'effets, dans l'ordre du pack.
constexpr std::array kFamilies = {"Swarms", "Particles", "Video", "Light", "Sculpted Shapes", "Ribbons and Text", "Deformations", "Picture"};

struct PageText { const char* name; const char* sentence; };
constexpr std::array<PageText, 5> kPages = {{
    {"Shows", "Complete shows, written to the beat. One click and the lights go down."},
    {"Scenes", "Worlds to play on any music: the same eight faders command every one of them."},
    {"Effects", "Ready to drop into your project. They follow the music at once, with a few big controls."},
    {"Technical examples", "Small projects that each explain one part of BBFx, kept from the previous version."},
    {"Your music", "Give BBFx a track: it listens to it, writes a show for it, and plays it."},
}};

/// Texte sur plusieurs lignes, coupé après la dernière qui tient.
void wrapped(ImDrawList* draw, ImVec2 at, float width, int lines, ImU32 color, const std::string& text) {
    const char* from = text.c_str();
    const char* end = from + text.size();
    ImFont* font = ImGui::GetFont();
    const float size = ImGui::GetFontSize();
    for (int line = 0; line < lines && from < end; ++line) {
        const char* to = font->CalcWordWrapPosition(size, from, end, width);
        if (to == from) ++to;
        if (line == lines - 1 && to < end) draw->AddText(at, color, fitText(std::string(from, end), width).c_str());
        else draw->AddText(at, color, from, to);
        at.y += ImGui::GetTextLineHeight() * 1.15f;
        from = to;
        while (from < end && *from == ' ') ++from;
    }
}

/// Une ligne de la colonne de gauche.
bool entry(const char* label, bool chosen) {
    const float height = ImGui::GetFrameHeight() * 1.25f;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const bool pressed = ImGui::InvisibleButton(label, {width, height}, ImGuiButtonFlags_EnableNav);
    auto* draw = ImGui::GetWindowDrawList();
    const bool hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
    if (chosen || hovered) draw->AddRectFilled(at, {at.x + width, at.y + height}, chosen ? IM_COL32(0, 90, 96, 160) : IM_COL32(255, 255, 255, 18), 5.0f);
    if (chosen) draw->AddRectFilled(at, {at.x + 3.0f, at.y + height}, kAccent, 2.0f);
    draw->AddText({at.x + 14.0f, at.y + (height - ImGui::GetTextLineHeight()) * 0.5f}, ImGui::GetColorU32(ImGuiCol_Text, chosen || hovered ? 1.0f : 0.78f), label);
    return pressed;
}

} // namespace

void GalleryPanel::show(bool on) {
    mShown = on;
    if (!on) mPreviews.clear();
}

void GalleryPanel::update(float dt) {
    mContents.readNext(mLua);
    if (!mShown) return;
    mClock += dt;
    mPreviews.update(dt);
}

void GalleryPanel::render(const std::vector<std::string>& recent) {
    if (!mShown) return;
    const auto* view = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(view->WorkPos);
    ImGui::SetNextWindowSize(view->WorkSize);
    ImGui::SetNextWindowViewport(view->ID);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(13, 14, 17, 255));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0f, 0.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("Gallery", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar(2);

    const float column = ImGui::GetFontSize() * 15.0f;
    const ImVec2 corner = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddRectFilled(corner, {corner.x + column, corner.y + view->WorkSize.y}, IM_COL32(20, 22, 26, 255));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {14.0f, 18.0f});
    ImGui::BeginChild("##column", {column, 0.0f}, ImGuiChildFlags_AlwaysUseWindowPadding);
    renderColumn(recent);
    ImGui::EndChild();
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {28.0f, 22.0f});
    ImGui::BeginChild(kPages[static_cast<int>(mPage)].name, {0.0f, 0.0f}, ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar(2);

    const PageText& page = kPages[static_cast<int>(mPage)];
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 2.1f);
    ImGui::TextUnformatted(page.name);
    ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text, kQuiet);
    ImGui::TextUnformatted(page.sentence);
    ImGui::PopStyleColor();
    ImGui::Dummy({0.0f, 6.0f});
    switch (mPage) {
    case Page::Shows: renderCards(Content::Kind::Show); break;
    case Page::Scenes: renderCards(Content::Kind::Scene); break;
    case Page::Effects: renderCards(Content::Kind::Effect); break;
    case Page::Examples: renderCards(Content::Kind::Example); break;
    case Page::Music: renderMusic(); break;
    }
    ImGui::EndChild();
    ImGui::End();
    ImGui::PopStyleColor(2);
}

void GalleryPanel::renderColumn(const std::vector<std::string>& recent) {
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 2.6f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kAccent), "BBFx");
    ImGui::PopFont();
    ImGui::TextDisabled("%s", BBFX_VERSION_STRING);
    ImGui::Dummy({0.0f, 10.0f});

    for (const Page page : {Page::Shows, Page::Scenes, Page::Effects, Page::Examples, Page::Music})
        if (entry(kPages[static_cast<int>(page)].name, page == mPage)) mPage = page;
    ImGui::Dummy({0.0f, 6.0f});
    ImGui::Separator();
    ImGui::Dummy({0.0f, 6.0f});
    if (entry("Guided tour", false)) actions.tour();
    ImGui::SetItemTooltip("Six steps, five minutes: your first show, from the track to the video file.");
    if (entry("Showcase", false)) actions.showcase();
    ImGui::SetItemTooltip("Every show, one after the other, without end. Esc comes back here.");
    ImGui::Dummy({0.0f, 6.0f});
    ImGui::Separator();
    ImGui::Dummy({0.0f, 6.0f});
    if (entry("New project", false)) actions.newProject();
    if (entry("Open a project...", false)) actions.openFile();
    int shown = 0;
    for (const auto& path : recent) {
        if (++shown > 4) break;
        const std::string name = std::filesystem::path(path).stem().string();
        ImGui::PushID(path.c_str());
        if (entry(fitText(name, ImGui::GetContentRegionAvail().x - 28.0f).c_str(), false)) actions.openProject(path);
        ImGui::SetItemTooltip("%s", path.c_str());
        ImGui::PopID();
    }

    const float foot = ImGui::GetFrameHeightWithSpacing() * 2.6f;
    const float left = ImGui::GetContentRegionAvail().y - foot;
    if (left > 0.0f) ImGui::Dummy({0.0f, left});
    if (ImGui::Checkbox("Open at startup", &openAtStart)) onOpenAtStart(openAtStart);
    if (ImGui::Button("Go to the workspace", {ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight() * 1.25f})) actions.close();
    ImGui::SetItemTooltip("Esc. The gallery is always in the File menu.");
}

void GalleryPanel::renderCards(Content::Kind kind) {
    if (kind == Content::Kind::Effect) {
        const auto tab = [this](const char* label, const std::string& family) {
            const bool chosen = mFamily == family;
            if (chosen) ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(0, 102, 108, 255));
            if (ImGui::Button(label)) mFamily = family;
            if (chosen) ImGui::PopStyleColor();
            ImGui::SameLine();
        };
        tab("All", "");
        for (const char* family : kFamilies) tab(family, family);
        ImGui::SetNextItemWidth(std::max(120.0f, std::min(260.0f, ImGui::GetContentRegionAvail().x)));
        ImGui::InputTextWithHint("##search", "Search", &mSearch);
        ImGui::Dummy({0.0f, 4.0f});
    }
    auto list = mContents.of(kind);
    if (kind == Content::Kind::Effect) {
        std::erase_if(list, [this](const Content* one) {
            return (!mFamily.empty() && one->family != mFamily)
                || (!mSearch.empty() && !containsText(one->title, mSearch) && !containsText(one->about, mSearch));
        });
        std::stable_sort(list.begin(), list.end(), [](const Content* a, const Content* b) {
            const auto rank = [](const Content* one) { return std::find(kFamilies.begin(), kFamilies.end(), one->family) - kFamilies.begin(); };
            return rank(a) < rank(b);
        });
    }
    ImGui::BeginChild("##cards", {0.0f, 0.0f}, ImGuiChildFlags_NavFlattened);
    const float gap = 18.0f, wanted = ImGui::GetFontSize() * (kind == Content::Kind::Show ? 27.0f : 21.0f);
    const float room = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ScrollbarSize * (ImGui::GetScrollMaxY() > 0.0f ? 0.0f : 1.0f);
    const int columns = std::max(1, static_cast<int>((room + gap) / (wanted + gap)));
    const float width = std::floor((room - gap * (columns - 1)) / columns);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {gap, gap});
    int index = 0;
    for (const Content* one : list) {
        if (index++ % columns) ImGui::SameLine();
        renderCard(*one, width);
    }
    ImGui::PopStyleVar();
    if (list.empty()) ImGui::TextDisabled(mContents.isRead() ? "Nothing matches." : "Reading...");
    ImGui::EndChild();
}

void GalleryPanel::renderCard(const Content& content, float width) {
    const float line = ImGui::GetTextLineHeight(), picture = std::floor(width / Previews::kRatio);
    const float buttons = ImGui::GetFrameHeight(), foot = line * 2.4f + buttons + 24.0f;
    const ImVec2 at = ImGui::GetCursorScreenPos(), end{at.x + width, at.y + picture + foot};
    ImGui::PushID(content.file.c_str());
    ImGui::BeginGroup();
    if (!ImGui::IsRectVisible(at, end)) {
        ImGui::Dummy({width, picture + foot});
        ImGui::EndGroup();
        ImGui::PopID();
        return;
    }
    auto* draw = ImGui::GetWindowDrawList();
    const bool playable = content.kind != Content::Kind::Example;
    const bool pressed = ImGui::InvisibleButton("##picture", {width, picture}, ImGuiButtonFlags_EnableNav);
    const bool hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
    draw->AddRectFilled(at, end, IM_COL32(24, 26, 31, 255), 7.0f);
    // Chaque aperçu a son propre départ : ils ne battent pas tous ensemble.
    const double clock = mClock + static_cast<double>(std::hash<std::string>{}(content.key) % 50) / 10.0;
    const auto frame = mPreviews.at(content.key, clock, content.kind != Content::Kind::Show);
    if (frame.texture) draw->AddImageRounded(frame.texture, at, {end.x, at.y + picture}, frame.from, frame.to, IM_COL32_WHITE, 7.0f, ImDrawFlags_RoundCornersTop);
    else draw->AddRectFilledMultiColor(at, {end.x, at.y + picture}, IM_COL32(16, 26, 34, 255), IM_COL32(28, 20, 36, 255), IM_COL32(18, 14, 24, 255), IM_COL32(10, 18, 24, 255));
    const ImU32 clear = IM_COL32(24, 26, 31, 0), dark = IM_COL32(24, 26, 31, 240);
    draw->AddRectFilledMultiColor({at.x, at.y + picture * 0.6f}, {end.x, at.y + picture}, clear, clear, dark, dark);
    if (hovered) {
        const ImVec2 middle{at.x + width * 0.5f, at.y + picture * 0.45f};
        const float size = picture * 0.13f;
        if (playable) {
            draw->AddCircleFilled(middle, size * 1.5f, IM_COL32(0, 0, 0, 130), 48);
            draw->AddTriangleFilled({middle.x - size * 0.5f, middle.y - size * 0.75f}, {middle.x - size * 0.5f, middle.y + size * 0.75f}, {middle.x + size * 0.85f, middle.y}, IM_COL32_WHITE);
        }
        draw->AddRect(at, end, kAccent, 7.0f, 0, 1.5f);
    }

    const float title = ImGui::GetStyle().FontSizeBase * 1.45f;
    ImGui::PushFont(nullptr, title);
    draw->AddText({at.x + 12.0f, at.y + picture - ImGui::GetTextLineHeight() - 6.0f}, IM_COL32_WHITE, fitText(content.title, width - 24.0f).c_str());
    ImGui::PopFont();
    const std::string& facts = content.kind == Content::Kind::Effect ? content.family : content.facts;
    if (!facts.empty()) {
        const ImVec2 size = ImGui::CalcTextSize(facts.c_str());
        draw->AddRectFilled({end.x - size.x - 20.0f, at.y + 8.0f}, {end.x - 8.0f, at.y + 14.0f + size.y}, IM_COL32(0, 0, 0, 150), 4.0f);
        draw->AddText({end.x - size.x - 14.0f, at.y + 11.0f}, IM_COL32(230, 230, 230, 255), facts.c_str());
    }
    wrapped(draw, {at.x + 12.0f, at.y + picture + 6.0f}, width - 24.0f, 2, kQuiet, content.error.empty() ? content.about : content.error);

    ImGui::SetCursorScreenPos({at.x + 12.0f, end.y - buttons - 10.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8.0f, 0.0f});
    bool play = pressed && playable;
    if (playable) {
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(0, 102, 108, 255));
        play |= ImGui::Button(content.kind == Content::Kind::Effect ? "Try" : "Play");
        ImGui::PopStyleColor();
        ImGui::SameLine();
    }
    if (content.kind == Content::Kind::Show) {
        if (ImGui::Button("How it's made")) actions.explain(content);
    } else if (content.kind == Content::Kind::Example) {
        if (ImGui::Button("Open") || pressed) actions.explain(content);
    } else {
        if (ImGui::Button("Add to my project")) actions.add(content);
    }
    ImGui::PopStyleVar();
    if (play) actions.play(content);
    ImGui::SetCursorScreenPos(at);
    ImGui::Dummy({width, picture + foot});
    ImGui::EndGroup();
    ImGui::PopID();
}

void GalleryPanel::renderMusic() {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const ImVec2 size{std::min(720.0f, ImGui::GetContentRegionAvail().x), 230.0f};
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(at, {at.x + size.x, at.y + size.y}, IM_COL32(24, 26, 31, 255), 8.0f);
    draw->AddRect(at, {at.x + size.x, at.y + size.y}, IM_COL32(0, 130, 136, 255), 8.0f, 0, 1.5f);
    ImGui::Dummy(size);
    ImGui::SetCursorScreenPos({at.x + 28.0f, at.y + 30.0f});
    ImGui::BeginGroup();
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.45f);
    ImGui::TextUnformatted(mProgress.empty() ? "Drop a track here" : mProgress.c_str());
    ImGui::PopFont();
    if (mProgress.empty()) {
        ImGui::TextDisabled("WAV, MP3, OGG or FLAC. Nothing leaves this PC.");
        ImGui::Dummy({0.0f, 16.0f});
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(0, 102, 108, 255));
        if (ImGui::Button("Choose a track...", {0.0f, ImGui::GetFrameHeight() * 1.4f})) actions.chooseTrack();
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::Button("Play live, with the microphone", {0.0f, ImGui::GetFrameHeight() * 1.4f})) actions.listen();
    } else {
        ImGui::Dummy({0.0f, 10.0f});
        ImGui::ProgressBar(mPart, {size.x - 56.0f, 8.0f}, "");
    }
    ImGui::EndGroup();
    ImGui::SetCursorScreenPos({at.x, at.y + size.y + 20.0f});
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size.x);
    ImGui::PushStyleColor(ImGuiCol_Text, kQuiet);
    ImGui::TextUnformatted("The quiet parts get slow, deep scenes; the drops get the strongest ones. Everything stays editable: the sections, "
                           "the scenes and the curves are in the project, as if you had written them.");
    ImGui::PopStyleColor();
    ImGui::PopTextWrapPos();
}

} // namespace bbfx
