#pragma once

#include "FixtureProfile.h"

#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

/// Ce que partagent les lectures de fiches d'autres logiciels : trois formats, un seul résultat.
namespace bbfx::light::draft {

/// Un canal tel que la source le range. `fineOf` : le nom du canal dont il est le second octet. `general` : la source en fait
/// le gradateur de tout l'appareil.
struct Slot { Channel channel; std::string name, fineOf; bool general = false; };
/// Réunit chaque canal fin au sien, où qu'il soit rangé, et ne laisse au niveau de la lampe qu'un gradateur par lumière : ceux
/// qui sont derrière le général restent grands ouverts, ceux d'une seconde lumière (fond, anneau, ultraviolet) restent fermés.
Mode gather(std::string name, std::vector<Slot> slots);
/// Un canal que BBFx ne conduit pas : il tient sa valeur de repos.
Slot still(const std::string& label, float rest = 0.0f, Does does = Does::effect);
/// Laisse un canal non conduit là où il ne fait rien. `places` : ses positions, `asked` : le repos que dit la source, -1 si elle
/// n'en dit rien. Jamais là où il couperait la lampe ou son ventilateur, ni où il relancerait l'appareil. Le nom du canal
/// garde celui de la position tenue : « Control: Reserved ».
void settle(Channel& channel, const std::vector<Range>& places, float asked = -1.0f);
/// Une position qui coupe la lampe ou son ventilateur, qui remet l'appareil à zéro ou qui allume un laser.
bool isHarmful(const std::string& label);

/// Ce que la source dit de l'appareil, quand elle le dit ; 0 ou vide : elle n'en dit rien.
struct Facts {
    std::string type;                                   ///< ses mots pour le genre : « Moving Head », « Pixel Bar »…
    std::string lens, bulb;
    float narrow = 0.0f, wide = 0.0f, lumens = 0.0f, kelvins = 0.0f;
    bool irregular = false;                             ///< ses cellules ne forment pas une grille : elles se conduisent ensemble
};
/// Vrai si BBFx sait éteindre la lampe dans ce mode : un gradateur, des couleurs, ou un obturateur qui se ferme.
bool goesDark(const Mode& mode);
/// Complète la fiche : genre, faisceau, course, motifs, corps. Ce que la source tait vient de l'usage pour ce genre, et la
/// fiche le dit (`estimated`). Lève std::runtime_error si rien n'y conduit de la lumière,
/// ou si c'est un laser ou une machine à fumée.
void finish(FixtureProfile& profile, const Facts& facts);

std::string lower(std::string_view text);
/// Le texte d'un fichier reçu : sans retours à la ligne ni espaces en trop, `most` octets au plus.
std::string tidy(std::string_view text, std::size_t most = 400);
/// « chauvet-dj » : « Chauvet DJ ».
std::string titled(const std::string& key);
/// Vrai si le texte, en minuscules, contient un de ces mots.
bool tells(const std::string& text, std::initializer_list<const char*> words);
/// Pareil, mais un mot du texte doit commencer par celui-là : « reset » n'est pas dans « preset ».
bool says(const std::string& text, std::initializer_list<const char*> words);
/// Le premier nombre après cette place ; faux s'il n'y en a pas. `at` avance derrière lui.
bool numberIn(const std::string& text, std::size_t& at, float& value);
/// Une teinte nommée dans le texte (« Light blue », « Congo »…), ou faux.
bool colorIn(const std::string& text, Ogre::ColourValue& color);
bool colorFromHex(const std::string& text, Ogre::ColourValue& color);
/// Milieu de la première plage de cette sorte, de 0 à 1 ; `otherwise` s'il n'y en a pas.
float middleOf(const Channel& channel, const char* is, float otherwise);
/// Ajoute un motif à la fiche et rend son rang, à partir de 1. Son dessin vient du nom, sinon d'un tour de la planche.
int addGobo(FixtureProfile& profile, const std::string& label);

} // namespace bbfx::light::draft
