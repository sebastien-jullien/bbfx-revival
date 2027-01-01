#pragma once

#include "Gl.h"

#include <OgreMaterial.h>
#include <OgreMesh.h>

#include <future>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>

namespace bbfx {

/// Lit et décode dans un autre fil les images dont une matière a besoin, puis les donne à la carte
/// graphique une par image : ce qui arrive pendant un show ne l'arrête pas.
///
/// Celui qui veut montrer une matière demande `ready` à chaque image et garde ce qu'il montrait
/// tant que la réponse est non.
class Preload {
public:
    static Preload& instance();

    /// Vrai quand rien ne reste à lire. Sinon la lecture est en route. Une image introuvable ou abîmée
    /// compte comme prête : c'est OGRE qui la signale.
    bool ready(const Ogre::TexturePtr& texture);
    bool ready(const Ogre::MaterialPtr& material);
    bool ready(const std::string& materialName);
    /// Une image des ressources, sous le nom que lui donne OGRE. Autre chose compte comme prêt.
    bool readyPicture(const std::string& name);
    /// Vrai si une image de ce nom existe : déjà connue d'OGRE, dans les ressources, ou fichier du disque.
    bool exists(const std::string& name) const;
    /// `shown` devient `wanted` dès que cette image est prête ; l'image d'avant reste d'ici là, et reste si `wanted` est introuvable.
    void follow(std::string& shown, const std::string& wanted) { if (shown != wanted && (wanted.empty() || exists(wanted)) && readyPicture(wanted)) shown = wanted; }
    /// Toutes les matières d'un maillage déjà chargé.
    bool ready(const Ogre::Mesh& mesh);

    /// Sur place, sans attendre : tout est prêt dès qu'on le demande, au prix d'une image longue. C'est
    /// ce qu'il faut à un export et à l'ouverture d'un projet ; c'est aussi l'état de départ.
    void setAtOnce(bool atOnce) { mAtOnce = atOnce; }
    bool isAtOnce() const { return mAtOnce; }

    /// Une fois par image : donne une image lue à la carte.
    void update();
    unsigned long getFrame() const { return mFrame; }
    /// Quelque chose n'est pas encore prêt : un décor en préparation doit rester éveillé.
    void noteWaiting() { mWaited = mFrame; }
    bool isWaiting() const { return mWaited + 1 >= mFrame; }
    /// Lectures en route (tests).
    std::size_t getPending() const { return mReading.size(); }
    void release();

private:
    struct Reading {
        Ogre::TexturePtr texture;
        std::future<std::unique_ptr<Ogre::Image>> coming;
        std::unique_ptr<Ogre::Image> image;         // lue
        std::optional<gl::Sending> sending;         // en route vers la carte
    };
    std::map<std::string, Reading> mReading;    // par nom de texture
    std::set<std::string> mRefused;             // illisibles : laissées à OGRE, qui les signale
    bool mAtOnce = true;
    unsigned long mFrame = 2, mWaited = 0;
};

} // namespace bbfx
