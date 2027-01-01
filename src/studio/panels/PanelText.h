#pragma once

#include "../../core/Language.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

/// Textes des panneaux : coupés à la place disponible, cherchés sans tenir compte des majuscules.
namespace bbfx {

/// Texte coupé pour tenir dans cette largeur.
inline std::string fitText(const std::string& text, float width) {
    if (ImGui::CalcTextSize(text.c_str()).x <= width) return text;
    std::string cut = text;
    while (!cut.empty() && ImGui::CalcTextSize((cut + "..").c_str()).x > width) {
        // Une lettre accentuée tient sur plusieurs octets : elle part en entier.
        while (cut.size() > 1 && (static_cast<unsigned char>(cut.back()) & 0xC0) == 0x80) cut.pop_back();
        cut.pop_back();
    }
    return cut + "..";
}

/// Largeur voulue, ou celle du texte s'il est plus long : une traduction n'est jamais coupée.
inline float wideEnough(const char* label, float width) {
    return std::max(width, ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f);
}
inline bool wideButton(const char* label, float width, float height = 0.0f) { return ImGui::Button(label, {wideEnough(label, width), height}); }
/// Colonne de largeur fixe, assez large pour son titre et la flèche de tri.
inline void fixedColumn(const char* label, float width, ImGuiTableColumnFlags flags = 0) {
    ImGui::TableSetupColumn(label, ImGuiTableColumnFlags_WidthFixed | flags, wideEnough(label, width - ImGui::GetFontSize()) + ImGui::GetFontSize());
}
/// Suite de la ligne à cette place, ou juste après ce qui précède si c'est plus loin.
inline void sameLineAt(float x) {
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(x, ImGui::GetCursorPosX()));
}

/// Suite de la ligne s'il reste cette largeur, sinon la ligne d'après : une barre de boutons n'est jamais coupée.
inline void sameLineIfFits(float needed) {
    ImGui::SameLine();
    if (ImGui::GetContentRegionAvail().x < needed) ImGui::NewLine();
}
inline void sameLineIfFits(const char* nextButton) { sameLineIfFits(wideEnough(nextButton, 0.0f)); }
/// Remarque en gris, sur autant de lignes qu'il faut.
inline void quietText(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

/// Une question ou une fenêtre du programme s'ouvre quand aucune autre n'attend. Faux : son tour viendra, la redemander.
inline bool openQuestion(const char* title) {
    if (ImGui::IsPopupOpen(title)) return true;
    if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId)) return false;
    // La touche qui vient de fermer la fenêtre d'avant répondrait aussi à celle-ci.
    for (const auto key : {ImGuiKey_Escape, ImGuiKey_Enter, ImGuiKey_KeypadEnter}) if (ImGui::IsKeyPressed(key, false)) return false;
    ImGui::OpenPopup(title);
    return true;
}

inline bool containsText(std::string_view text, std::string_view wanted) {
    if (wanted.empty()) return true;                                // rien de cherché : tout convient, même un texte vide
    const auto found = [](std::string_view in, std::string_view what) {
        return std::search(in.begin(), in.end(), what.begin(), what.end(), [](unsigned char a, unsigned char b) {
            return std::tolower(a) == std::tolower(b);
        }) != in.end();
    };
    const auto accented = [](std::string_view s) { return std::any_of(s.begin(), s.end(), [](char c) { return c == '\xC2' || c == '\xC3' || c == '\xC5'; }); };
    if (!accented(text) && !accented(wanted)) return found(text, wanted);
    return found(withoutAccents(text), withoutAccents(wanted));     // « lumiere » trouve « Lumière »
}

} // namespace bbfx
