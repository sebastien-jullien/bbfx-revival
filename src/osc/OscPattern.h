#pragma once

#include <cstddef>
#include <string>

namespace bbfx {

/// Vrai si `text` suit ce motif : `*` y remplace n'importe quelle suite, `?` un caractère.
inline bool globMatch(const std::string& pattern, const std::string& text) {
    std::size_t p = 0, t = 0, star = std::string::npos, from = 0;
    while (t < text.size()) {
        if (p < pattern.size() && pattern[p] == '*') { star = p++; from = t; }
        else if (p < pattern.size() && (pattern[p] == text[t] || pattern[p] == '?')) { ++p; ++t; }
        else if (star != std::string::npos) { p = star + 1; t = ++from; }
        else return false;
    }
    while (p < pattern.size() && pattern[p] == '*') ++p;
    return p == pattern.size();
}

} // namespace bbfx
