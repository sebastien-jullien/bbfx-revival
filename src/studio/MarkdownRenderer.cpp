#include "MarkdownRenderer.h"
#include "OpenExternal.h"
#include "../core/Language.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <string_view>
#include <utility>
#include <vector>

namespace bbfx {

namespace {

constexpr ImVec4 kCode{0.85f, 0.85f, 0.65f, 1.0f}, kLink{0.45f, 0.75f, 1.0f, 1.0f}, kQuote{0.75f, 0.75f, 0.9f, 1.0f};
constexpr ImVec4 kTitles[] = {{1.0f, 0.75f, 0.35f, 1.0f}, {1.0f, 0.9f, 0.5f, 1.0f}, {0.95f, 0.95f, 0.8f, 1.0f}};

/// Un bout de ligne d'un seul aspect.
struct Span {
    std::string text, url;
    bool bold = false, italic = false, code = false;
};

/// L'adresse d'un lien, sans ses chevrons. Vers un endroit de BBFx, « %20 » redevient une espace.
std::string addressOf(std::string_view written) {
    if (const auto title = written.find(" \""); title != std::string_view::npos) written = written.substr(0, title);
    if (written.size() > 1 && written.front() == '<' && written.back() == '>') written = written.substr(1, written.size() - 2);
    if (!written.starts_with("panel:") && !written.starts_with("node:") && !written.starts_with("page:")) return std::string(written);
    std::string out;
    for (std::size_t i = 0; i < written.size(); ++i) {
        unsigned value = 0;
        const auto* from = written.data() + i + 1;
        if (written[i] == '%' && i + 2 < written.size() && std::from_chars(from, from + 2, value, 16).ptr == from + 2) {
            out += static_cast<char>(value);
            i += 2;
        } else out += written[i];
    }
    return out;
}

/// Où se ferme le crochet ou la parenthèse ouvert à cette place, en comptant ceux du dedans.
std::size_t closingOf(std::string_view line, std::size_t open) {
    const char in = line[open], out = in == '[' ? ']' : ')';
    int depth = 0;
    for (auto i = open; i < line.size(); ++i) {
        if (line[i] == '\\') ++i;
        else if (line[i] == in) ++depth;
        else if (line[i] == out && --depth == 0) return i;
    }
    return std::string_view::npos;
}

/// Découpe une ligne. Une marque sans sa pareille reste un caractère comme un autre.
std::vector<Span> spansOf(std::string_view line) {
    std::vector<Span> spans;
    Span now;
    char mark = 0;                  // ce qui a ouvert l'italique
    const auto flush = [&] {
        if (!now.text.empty()) spans.push_back(now);
        now.text.clear();
    };
    for (std::size_t i = 0; i < line.size();) {
        const char c = line[i];
        if (c == '\\' && i + 1 < line.size() && std::ispunct(static_cast<unsigned char>(line[i + 1]))) {
            now.text += line[i + 1];
            i += 2;
            continue;
        }
        if (c == '`') {
            if (const auto close = line.find('`', i + 1); close != std::string_view::npos) {
                flush();
                spans.push_back({std::string(line.substr(i + 1, close - i - 1)), {}, now.bold, now.italic, true});
                i = close + 1;
                continue;
            }
        }
        if (c == '[') {
            // Un lien : le crochet se ferme, et la parenthèse suit aussitôt.
            const auto middle = closingOf(line, i);
            const bool link = middle != std::string_view::npos && middle + 1 < line.size() && line[middle + 1] == '(';
            const auto close = link ? closingOf(line, middle + 1) : std::string_view::npos;
            if (close != std::string_view::npos) {
                flush();
                for (auto one : spansOf(line.substr(i + 1, middle - i - 1))) {
                    one.url = addressOf(line.substr(middle + 2, close - middle - 2));
                    if (one.url == "panel:" + one.text) one.text = tr(one.text);        // le nom que montre l'écran
                    one.bold = one.bold || now.bold;
                    spans.push_back(std::move(one));
                }
                i = close + 1;
                continue;
            }
        }
        if (line.substr(i, 2) == "**" && (now.bold || line.find("**", i + 2) != std::string_view::npos)) {
            flush();
            now.bold = !now.bold;
            i += 2;
            continue;
        }
        if (c == '*' || c == '_') {
            const auto blank = [&](std::size_t at) { return at >= line.size() || std::isspace(static_cast<unsigned char>(line[at])); };
            const auto word = [&](std::size_t at) { return at < line.size() && (std::isalnum(static_cast<unsigned char>(line[at])) || static_cast<unsigned char>(line[at]) >= 0x80); };
            // Un tiret bas au milieu d'un mot n'est pas une marque ; seule la marque qui a ouvert ferme.
            const auto closes = [&](std::size_t at) { return line[at] == c && !blank(at - 1) && !(c == '_' && word(at + 1)); };
            bool turns = now.italic && c == mark && closes(i);
            if (!now.italic && !blank(i + 1) && !(c == '_' && i > 0 && word(i - 1)))
                for (auto at = i + 2; at < line.size() && !turns; ++at) turns = closes(at);
            if (turns) {
                flush();
                now.italic = !now.italic;
                mark = c;
                ++i;
                continue;
            }
        }
        now.text += c;
        ++i;
    }
    flush();
    return spans;
}

int gLinks = 0;          ///< mots cliquables déjà dessinés dans ce texte : chacun a son identité

/// Écrit ces bouts à la suite, mot par mot, en passant à la ligne à la largeur disponible.
void write(const std::vector<Span>& spans, const MarkdownRenderer::OnLink& onLink) {
    const float left = ImGui::GetCursorPosX(), right = left + ImGui::GetContentRegionAvail().x;
    float x = left;
    bool first = true;
    bool glued = false;                         // aucun espace avant ce mot : un point après un lien, par exemple
    bool kept = true;                           // les mots collés tiennent ensemble sur une ligne
    // Ce qui suit un mot sans espace, dans les morceaux d'après.
    const auto following = [&](std::size_t from) {
        std::string joined;
        for (; from < spans.size(); ++from) {
            const auto space = spans[from].text.find(' ');
            joined += spans[from].text.substr(0, space);
            if (space != std::string::npos) break;
        }
        return joined.empty() ? 0.0f : ImGui::CalcTextSize(joined.c_str()).x;
    };
    auto* list = ImGui::GetWindowDrawList();
    for (std::size_t s = 0; s < spans.size(); ++s) {
        const auto& span = spans[s];
        ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        if (!span.url.empty()) color = kLink;
        else if (span.code) color = kCode;
        else if (span.italic) color = {color.x * 0.88f, color.y * 0.88f, color.z * 0.88f, color.w};
        for (std::size_t i = 0; i < span.text.size();) {
            // Un mot et les espaces qui le suivent.
            auto end = std::min(span.text.find(' ', i), span.text.size());
            const auto word = span.text.substr(i, end - i);
            while (end < span.text.size() && span.text[end] == ' ') ++end;
            const auto whole = span.text.substr(i, end - i);
            i = end;
            const float width = ImGui::CalcTextSize(word.c_str()).x;
            float needed = width;
            if (glued) needed = kept ? 0.0f : width;
            else {
                const float together = i == span.text.size() && whole == word ? width + following(s + 1) : width;
                kept = together <= right - left;
                if (kept) needed = together;
            }
            if (!first) {
                if (x + needed > right && x > left) {
                    ImGui::SetCursorPosX(left);
                    x = left;
                    if (word.empty()) continue;             // pas d'espace en début de ligne
                } else {
                    ImGui::SameLine(0.0f, 0.0f);
                }
            }
            first = false;
            glued = whole == word;
            const ImVec2 at = ImGui::GetCursorScreenPos();
            ImGui::PushStyleColor(ImGuiCol_Text, color);
            if (width > right - left) {                      // une adresse plus longue que la ligne
                ImGui::PushTextWrapPos(0.0f);
                ImGui::TextUnformatted(word.c_str());
                ImGui::PopTextWrapPos();
            } else ImGui::TextUnformatted(whole.c_str());
            ImGui::PopStyleColor();
            if (!span.url.empty()) {                         // un vrai bouton par-dessus : il se prend aussi au clavier
                const ImVec2 size = ImGui::GetItemRectSize();
                ImGui::SetCursorScreenPos(at);
                ImGui::PushID(gLinks++);
                ImGui::InvisibleButton(word.empty() ? " " : word.c_str(), {std::max(size.x, 1.0f), std::max(size.y, 1.0f)});
                ImGui::PopID();
            }
            // Le caractère gras n'existe pas dans la police : le texte est posé deux fois, à peine décalé.
            if (span.bold && width <= right - left) list->AddText({at.x + 0.7f, at.y}, ImGui::GetColorU32(color), whole.c_str());
            if (!span.url.empty()) {
                if (ImGui::IsItemHovered()) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    if (isOpenableLink(span.url)) ImGui::SetTooltip("%s", span.url.c_str());
                    const ImVec2 low = ImGui::GetItemRectMin(), high = ImGui::GetItemRectMax();
                    list->AddLine({low.x, high.y}, high, ImGui::GetColorU32(kLink));
                }
                if (ImGui::IsItemClicked() || (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Space, false))) {
                    if (onLink) onLink(span.url);
                    else openLink(span.url);
                }
            }
            x += ImGui::CalcTextSize(whole.c_str()).x;
        }
    }
    if (first) ImGui::NewLine();
}

std::string_view trimmed(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.remove_suffix(1);
    return text;
}

/// Les cases d'une ligne de tableau.
std::vector<std::string> cells(std::string_view line) {
    line = trimmed(line);
    if (line.starts_with('|')) line.remove_prefix(1);
    if (line.ends_with('|') && !line.ends_with("\\|")) line.remove_suffix(1);
    std::vector<std::string> out{""};
    bool code = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size() && line[i + 1] == '|') {
            out.back() += line[++i];
            continue;
        }
        if (line[i] == '`') code = !code;
        if (line[i] == '|' && !code) out.emplace_back();
        else out.back() += line[i];
    }
    for (auto& one : out) one = std::string(trimmed(one));
    return out;
}

bool isRule(std::string_view line) {
    return line.find('-') != std::string_view::npos && line.find_first_not_of("|-: ") == std::string_view::npos && line.find('|') != std::string_view::npos;
}

void table(const std::vector<std::string_view>& lines, int id, const MarkdownRenderer::OnLink& onLink) {
    const auto head = cells(lines.front());
    const auto count = static_cast<int>(head.size());
    if (count > 32) {               // trop de colonnes pour un tableau : le texte reste lisible
        for (const auto line : lines) ImGui::TextWrapped("%s", std::string(line).c_str());
        return;
    }
    ImGui::PushID(id);
    if (ImGui::BeginTable("##table", count, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        for (std::size_t row = 0; row < lines.size(); ++row) {
            if (row == 1 && isRule(lines[1])) continue;
            const auto texts = cells(lines[row]);
            ImGui::TableNextRow(row == 0 ? ImGuiTableRowFlags_Headers : ImGuiTableRowFlags_None);
            for (int i = 0; i < count; ++i) {
                ImGui::TableSetColumnIndex(i);
                if (static_cast<std::size_t>(i) >= texts.size()) continue;
                auto spans = spansOf(texts[static_cast<std::size_t>(i)]);
                if (row == 0) for (auto& span : spans) span.bold = true;
                write(spans, onLink);
            }
        }
        ImGui::EndTable();
    }
    ImGui::PopID();
}

void codeBlock(std::string text, int id) {
    while (!text.empty() && text.back() == '\n') text.pop_back();
    const auto lines = static_cast<float>(std::count(text.begin(), text.end(), '\n') + 1);
    const auto& style = ImGui::GetStyle();
    ImGui::PushID(id);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.14f, 1.0f));
    const float height = std::min(lines, 24.0f) * ImGui::GetTextLineHeight() + style.WindowPadding.y * 2.0f + style.ScrollbarSize;
    if (ImGui::BeginChild("##code", {0.0f, height}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar)) {
        ImGui::PushStyleColor(ImGuiCol_Text, kCode);
        ImGui::TextUnformatted(text.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    if (ImGui::BeginPopupContextItem("##copy")) {
        if (ImGui::MenuItem(trLabel("Copy"))) ImGui::SetClipboardText(text.c_str());
        ImGui::EndPopup();
    }
    ImGui::PopID();
}

} // namespace

std::string MarkdownRenderer::printable(const std::string& text) {
    static constexpr std::pair<unsigned, const char*> kNearest[] = {
        {0x00A0, " "}, {0x2009, " "}, {0x202F, " "}, {0x2018, "'"}, {0x2019, "'"}, {0x201C, "\""}, {0x201D, "\""}, {0x2010, "-"}, {0x2011, "-"}, {0x2013, "-"}, {0x2014, "-"},
        {0x2212, "-"}, {0x2022, "-"}, {0x2026, "..."}, {0x2190, "<-"}, {0x2192, "->"}, {0x2194, "<->"}, {0x21D2, "=>"}, {0x2248, "~"}, {0x2264, "<="}, {0x2265, ">="}, {0x2260, "!="}};
    auto* font = ImGui::GetFont();
    if (std::all_of(text.begin(), text.end(), [](char c) { return static_cast<unsigned char>(c) < 0x80; })) return text;
    std::string out;
    for (const char *at = text.data(), *end = at + text.size(); at < end;) {
        unsigned c = 0;
        const int size = std::max(1, ImTextCharFromUtf8(&c, at, end));
        if (c < 0x80 || (c <= IM_UNICODE_CODEPOINT_MAX && font->IsGlyphInFont(static_cast<ImWchar>(c)))) out.append(at, static_cast<std::size_t>(size));
        else if (const auto* near = std::find_if(std::begin(kNearest), std::end(kNearest), [c](const auto& one) { return one.first == c; }); near != std::end(kNearest)) out += near->second;
        at += size;
    }
    return out;
}

std::vector<MarkdownRenderer::Piece> MarkdownRenderer::pieces(const std::string& line) {
    std::vector<Piece> out;
    for (const auto& one : spansOf(line)) out.push_back({one.text, one.url, one.italic});
    return out;
}
std::vector<std::string> MarkdownRenderer::cellsOf(const std::string& line) { return cells(line); }

void MarkdownRenderer::draw(const std::string& written, const OnLink& onLink) {
    gLinks = 0;
    const auto markdown = printable(written);
    std::vector<std::string_view> lines;
    for (std::size_t begin = 0; begin <= markdown.size();) {
        const auto end = std::min(markdown.find('\n', begin), markdown.size());
        auto line = std::string_view(markdown).substr(begin, end - begin);
        if (line.ends_with('\r')) line.remove_suffix(1);
        lines.push_back(line);
        begin = end + 1;
    }
    const float indent = ImGui::GetFontSize() * 1.2f;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto line = lines[i];
        const auto text = trimmed(line);
        const int id = static_cast<int>(i);
        if (text.starts_with("```")) {
            std::string code;
            for (++i; i < lines.size() && !trimmed(lines[i]).starts_with("```"); ++i) code.append(lines[i]).push_back('\n');
            codeBlock(std::move(code), id);
            continue;
        }
        if (text.empty()) { ImGui::Spacing(); continue; }
        if (text == "---" || text == "***" || text == "___") { ImGui::Separator(); continue; }
        if (text.starts_with('|') && i + 1 < lines.size() && isRule(lines[i + 1])) {
            std::vector<std::string_view> rows;
            for (; i < lines.size() && trimmed(lines[i]).starts_with('|'); ++i) rows.push_back(lines[i]);
            --i;
            table(rows, id, onLink);
            continue;
        }
        if (const auto marks = text.find_first_not_of('#'); marks != std::string_view::npos && marks >= 1 && marks <= 6 && text[marks] == ' ') {
            if (i > 0) ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, kTitles[std::min<std::size_t>(marks, 3) - 1]);
            auto spans = spansOf(text.substr(marks + 1));
            for (auto& span : spans) span.bold = marks < 3;
            write(spans, onLink);
            ImGui::PopStyleColor();
            if (marks < 3) ImGui::Separator();
            continue;
        }
        if (text.starts_with('>')) {
            const ImVec2 at = ImGui::GetCursorScreenPos();
            ImGui::Indent(indent);
            ImGui::PushStyleColor(ImGuiCol_Text, kQuote);
            write(spansOf(trimmed(text.substr(1))), onLink);
            ImGui::PopStyleColor();
            ImGui::Unindent(indent);
            ImGui::GetWindowDrawList()->AddLine({at.x + indent * 0.4f, at.y}, {at.x + indent * 0.4f, ImGui::GetCursorScreenPos().y - ImGui::GetStyle().ItemSpacing.y}, ImGui::GetColorU32(kQuote), 2.0f);
            continue;
        }
        // Une liste, avec son niveau : deux espaces au moins par niveau.
        const float level = static_cast<float>(std::min<std::size_t>(line.find_first_not_of(' ') / 2, 6));
        if (text.starts_with("- ") || text.starts_with("* ") || text.starts_with("+ ")) {
            if (level > 0.0f) ImGui::Indent(indent * level);
            ImGui::Bullet();
            write(spansOf(trimmed(text.substr(2))), onLink);
            if (level > 0.0f) ImGui::Unindent(indent * level);
            continue;
        }
        const auto digits = std::min(text.find_first_not_of("0123456789"), text.size());
        if (digits > 0 && digits < 4 && text.substr(digits, 2) == ". ") {
            if (level > 0.0f) ImGui::Indent(indent * level);
            ImGui::TextDisabled("%s.", std::string(text.substr(0, digits)).c_str());
            ImGui::SameLine();
            write(spansOf(trimmed(text.substr(digits + 2))), onLink);
            if (level > 0.0f) ImGui::Unindent(indent * level);
            continue;
        }
        write(spansOf(text), onLink);
    }
}

} // namespace bbfx
