#pragma once

#include "BodyPieces.h"
#include "FixtureProfile.h"

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

/// Lecture des fiches d'autres logiciels. Un fichier reçu est une donnée : tailles bornées, chemins d'archive refusés,
/// aucune entité externe, aucun autre fichier ouvert. Une faute lève std::runtime_error, avec une phrase pour l'utilisateur.
namespace bbfx::light {

/// Une pièce du corps d'une fiche reçue, et le nom de maillage que la fiche lui donne.
struct NamedPiece { std::string name; BodyPiece piece; };

FixtureProfile fromOpenFixtureLibrary(const std::string& json, const std::string& maker, const std::string& name);
FixtureProfile fromQlcPlus(const std::string& xml);
/// `pieces` reçoit le corps du fichier ; nul, ou sans modèle 3D lisible : la fiche prend le corps de la maison qui lui va.
FixtureProfile fromGdtf(const std::string& path, std::vector<NamedPiece>* pieces = nullptr);

/// Un appareil placé par un fichier MVR, en unités de la scène. `profile` : le nom de sa fiche dans la bibliothèque.
/// `turn` : en degrés, comme `rotation.*` d'un FixtureNode qui regarde vers le bas. `universe` 0 : sans adresse.
struct PlacedFixture { std::string name, profile, mode; Ogre::Vector3 place, turn; int universe = 0, channel = 0; };
std::vector<PlacedFixture> rigFromMvr(const std::string& path, std::vector<FixtureProfile>& profiles);

/// Tout ce que porte un fichier, avant d'entrer dans la bibliothèque. Tant qu'il n'y est pas, `placed[i].profile` est le
/// rang d'une fiche de `profiles` écrit « #3 », ou le nom que le fichier donne à une fiche qu'il ne porte pas.
struct Arrived {
    std::vector<FixtureProfile> profiles;
    std::vector<NamedPiece> pieces;
    std::vector<PlacedFixture> placed;
    std::vector<std::string> notes;                     ///< ce qui n'a pas pu se lire, une phrase chacun
};
/// Lit un .json (BBFx ou Open Fixture Library), .qxf, .gdtf ou .mvr. Peut tourner dans un autre fil.
Arrived readFixtures(const std::string& path);

} // namespace bbfx::light
