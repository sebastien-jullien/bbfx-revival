#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace bbfx {

/// Morceaux d'une liste écrite à la main, sans les espaces qui les entourent ; un morceau vide ne compte pas.
inline std::vector<std::string> writtenList(const std::string& text, char separator = ';') {
    std::vector<std::string> pieces;
    for (std::size_t from = 0; from <= text.size();) {
        const auto end = std::min(text.find(separator, from), text.size());
        const auto piece = text.substr(from, end - from);
        if (const auto first = piece.find_first_not_of(" \t\r\n"); first != std::string::npos)
            pieces.push_back(piece.substr(first, piece.find_last_not_of(" \t\r\n") - first + 1));
        from = end + 1;
    }
    return pieces;
}

} // namespace bbfx
