#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace bbfx {

/// Le texte sans ses accents, pour comparer et chercher : « Lumière » devient « Lumiere », « œ » devient « oe ».
std::string withoutAccents(std::string_view text);

/// Le début d'un texte, sans jamais couper une lettre qui tient sur plusieurs octets.
std::string beginningOf(std::string_view text, std::size_t most);

} // namespace bbfx
