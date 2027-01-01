#pragma once

#include "../bbfx.h"
#include <OgrePrerequisites.h>

namespace bbfx {

class AnimationNode; // forward

class AnimationPort {
    friend class AnimationNode;
    friend class Animator; // for renameNode() access to mFullName
public:
    AnimationPort(const string& name = "", Ogre::Real value = 0.0f, bool multiLink = false);
    virtual ~AnimationPort();

    AnimationNode* getNode() const;
    const string& getName() const;
    const string& getFullName() const;

    Ogre::Real getValue() const;
    virtual void setValue(Ogre::Real value);
    /// Valeur à la création du nœud.
    Ogre::Real getStartValue() const { return mStart; }

    /// Multi-link ports accept N incoming connections without overwriting.
    bool isMultiLink() const { return mMultiLink; }

    /// Entrée qui désigne un nœud (manette, clip) : sa valeur n'est pas un réglage.
    AnimationPort* linkOnly() { mLinkOnly = true; return this; }
    bool isLinkOnly() const { return mMultiLink || mLinkOnly; }

    /// Entrée dont chaque nombre entier est un choix (forme d'onde) : un fondu passe de l'un à l'autre, jamais entre les deux.
    void asChoice() { mChoice = true; }
    bool isChoice() const { return mChoice; }

protected:
    AnimationNode* mNode = nullptr;
    string mName;
    string mFullName;
    Ogre::Real mValue = 0.0f;
    Ogre::Real mStart = 0.0f;
    Ogre::Real mPassed = 0.0f;  ///< valeur déjà donnée au réglage du même nom (AnimationNode::settingsFollow)
    bool mMultiLink = false;
    bool mLinkOnly = false;
    bool mChoice = false;
    bool mInput = false;        ///< entrée du nœud : un changement le réveille
};

} // namespace bbfx
