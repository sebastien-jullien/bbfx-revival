#include "PlainText.h"

namespace bbfx {

std::string withoutAccents(std::string_view text) {
    // Lettres latines sur deux octets : U+00C0 à U+017F.
    static constexpr const char* kLatin[] = {
        "A", "A", "A", "A", "A", "A", "AE", "C", "E", "E", "E", "E", "I", "I", "I", "I", "D", "N", "O", "O", "O", "O", "O", "", "O", "U", "U", "U", "U", "Y", "TH", "ss",
        "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e", "i", "i", "i", "i", "d", "n", "o", "o", "o", "o", "o", "", "o", "u", "u", "u", "u", "y", "th", "y"};
    static constexpr std::string_view kMore = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOo"
                                              "RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto lead = static_cast<unsigned char>(text[i]);
        const auto next = i + 1 < text.size() ? static_cast<unsigned char>(text[i + 1]) : 0;
        if (lead == 0xC2 && next == 0xA0) { out += ' ', ++i; continue; }        // espace qui ne se coupe pas
        if (lead < 0xC3 || lead > 0xC5 || next < 0x80 || next > 0xBF) { out += text[i]; continue; }
        const int letter = (lead & 0x1F) << 6 | (next & 0x3F);
        ++i;
        if (letter == 0x152 || letter == 0x153) out += letter == 0x152 ? "OE" : "oe";
        else if (letter == 0x132 || letter == 0x133) out += letter == 0x132 ? "IJ" : "ij";
        else if (letter < 0x100) out += kLatin[letter - 0xC0];
        else out += kMore[static_cast<std::size_t>(letter - 0x100)];
    }
    return out;
}

std::string beginningOf(std::string_view text, std::size_t most) {
    if (most >= text.size()) return std::string(text);
    while (most > 0 && (static_cast<unsigned char>(text[most]) & 0xC0) == 0x80) --most;
    return std::string(text.substr(0, most));
}

} // namespace bbfx
