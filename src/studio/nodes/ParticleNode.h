#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/Animator.h"
#include "../../core/ParamSpec.h"
#include <OgreSceneManager.h>
#include <OgreParticleSystem.h>
#include <OgreColourValue.h>
namespace bbfx {
class ParticleNode : public AnimationNode {
public:
    ParticleNode(const std::string& name, Ogre::SceneManager* scene);
    ~ParticleNode() override;
    void update() override;
    void restartAt(double seconds) override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    void onLinkChanged() override;
    std::string getTypeName() const override { return "ParticleNode"; }
    Ogre::SceneNode* getSceneNode() const { return mSceneNode; }
    Ogre::ParticleSystem* getSystem() const { return mPsys; }
    const std::string& getTemplateName() const { return mTemplateName; }
    /// Le rendu HDR additionne sans limite : ces particules, faites pour une image bornée, y finiraient en blanc.
    /// Leur somme s'arrête alors à la pleine lumière, et garde sa couleur.
    static void setBounded(bool on);
private:
    void resolveTarget();
    /// Montre ou cache les particules, selon ce nœud et l'objet qui les porte.
    void showNow();
    /// Retient ce que dit le modèle, à rendre quand une entrée revient à -1.
    void rememberTemplate();
    /// Montre les couleurs voulues par le modèle de particules.
    static void showColours(Ogre::ParticleSystem& system);
    static void boundLight(Ogre::Material& material);
    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mSceneNode = nullptr;
    Ogre::ParticleSystem* mPsys = nullptr;
    ParamSpec mSpec;
    std::string mTemplateName;
    std::string mTargetNodeName;
    // Colour override state (I-1690)
    bool mColorOverride = false;
    bool mAffectorsRemoved = false;  // colour affectors stripped when override active
    Ogre::ColourValue mOverrideColour = Ogre::ColourValue::White;
    float mPrevSize = -1.0f;
    float mPrevVelocity = -1.0f;
    float mPrevLifetime = -999.0f;
    // Original template values for multiplier mode
    float mOrigWidth = 1.0f, mOrigHeight = 1.0f;
    float mOrigVelMin = 50.0f, mOrigVelMax = 150.0f;
    float mOrigRate = 10.0f, mOrigLifeMin = 5.0f, mOrigLifeMax = 5.0f;
};
} // namespace bbfx
