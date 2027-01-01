#pragma once

#include "OwnedTexture.h"

#include <OgreMaterial.h>

#include <initializer_list>
#include <memory>
#include <string>
#include <utility>

namespace bbfx {

class AnimationNode;
class AnimationPort;

/// Nom de la texture que montre le nœud relié à cette entrée : vidéo, bruit, spectre, mélange…
/// Vide si rien n'est relié ou si le nœud n'a pas encore d'image.
std::string linkedPicture(const AnimationNode& node, const char* port);
/// Vrai si l'image reliée à cette entrée laisse voir au travers : une vidéo dont une couleur est retirée, un fluide sans fond, une silhouette.
bool linkedSeeThrough(const AnimationNode& node, const char* port);
/// La même question pour un nœud donné.
std::string pictureOf(const AnimationNode& node);

/// Ce que donne la sortie d'un nœud relié. Une sortie « slot_1 » donne le réglage « slot_1_texture » ; une
/// autre, le premier de ces réglages qui n'est pas vide.
std::string offeredBy(const AnimationPort& output, std::initializer_list<const char*> settings);

/// Vrai si un nœud fait cette matière et en bouge les couches : elle se montre telle quelle, une copie resterait figée.
bool isMovingMixture(const Ogre::MaterialPtr& material);

/// La texture de ce nom, chargée si elle ne l'était pas : déjà connue d'OGRE, fichier des ressources
/// ou chemin d'une image. Nulle si elle n'existe pas.
Ogre::TexturePtr pictureTexture(const std::string& name);

/// Taille voisine dont chaque côté tient entre ces bornes, aux mêmes proportions. Une image très allongée passe sous la plus petite.
std::pair<unsigned, unsigned> fitted(unsigned width, unsigned height, unsigned least, unsigned most);

/// Une matière à plusieurs couches rendue à plat dans une texture : ce qui ne sait lire qu'une image
/// peut ainsi montrer un mélange ou un fondu.
class MaterialPicture {
public:
    explicit MaterialPicture(std::string name) : mName(std::move(name)) {}
    void draw(const Ogre::MaterialPtr& material, unsigned width, unsigned height);
    void release();
    const std::string& getName() const { return mName; }

private:
    struct Table;                       // le décor vide où toutes les matières se dessinent
    static std::weak_ptr<Table> sTable;
    std::shared_ptr<Table> mTable;
    std::string mName;
    OwnedTexture mTexture;
};

} // namespace bbfx
