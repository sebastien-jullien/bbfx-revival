#pragma once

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

inline bool containsText(std::string_view text, std::string_view wanted) {
    return std::search(text.begin(), text.end(), wanted.begin(), wanted.end(), [](unsigned char a, unsigned char b) {
        return std::tolower(a) == std::tolower(b);
    }) != text.end();
}

} // namespace bbfx
