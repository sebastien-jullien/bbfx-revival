#pragma once

#include <OgreMaterial.h>
#include <OgreVector.h>

#include <string>
#include <vector>

/// Matières physiques : celles qui viennent de `BBFx/Matter` (bbfx_matters.material). Leurs valeurs
/// sont des constantes de leur shader, lues et changées ici par leur nom.
namespace bbfx::matter {

/// Un réglage d'une matière, tel qu'on le montre.
struct Setting {
    const char* name;           ///< entrée, réglage et constante du shader
    const char* label;
    float value, low, high;
    const char* tip;
    int part = -1;              ///< composante d'une constante à quatre valeurs ; -1 : constante simple
    const char* constant = nullptr;     ///< si elle ne porte pas le nom du réglage
    const char* source() const { return constant ? constant : name; }
};
const std::vector<Setting>& settings();

/// Images d'une matière : réglage, libellé, unité de texture.
struct Picture { const char* name; const char* label; int unit; };
const std::vector<Picture>& pictures();
/// Image d'un point blanc : la place est libre.
inline constexpr const char* kNoPicture = "bbfx_none.png";

/// Motifs calculés, dans l'ordre des numéros de matter.glsl.
const std::vector<const char*>& patterns();

bool is(const Ogre::Material& material);
bool is(const std::string& name);
/// Les matières livrées, dans l'ordre de leur nom complet (`Matter/Gold`…).
std::vector<std::string> library();

Ogre::Vector4 get(const Ogre::Material& material, const std::string& constant);
void set(Ogre::Material& material, const std::string& constant, const Ogre::Vector4& value);
/// Valeur d'un réglage.
float read(const Ogre::Material& material, const Setting& setting);
void write(Ogre::Material& material, const Setting& setting, float value);

std::string picture(const Ogre::Material& material, int unit);
/// Change une image ; un nom vide la retire.
void setPicture(Ogre::Material& material, int unit, const std::string& texture);
/// Mélange avec ce qui est derrière, seulement si la matière laisse passer la vue.
void setOpacity(Ogre::Material& material, float opacity, bool holes = false);

/// Change à chaque retouche d'une matière livrée ou créée : les nœuds qui en portent une copie la refont.
int& revision();

} // namespace bbfx::matter
