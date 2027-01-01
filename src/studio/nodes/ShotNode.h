#pragma once

#include "../../core/NodeSettings.h"
#include "../ShowCamera.h"
#include "../../core/Cued.h"

#include <OgreSceneManager.h>

#include <vector>

namespace bbfx {

/// Un plan de caméra (OBJ-360-230) : fixe, orbite, travelling, grue, épaule, plongée ou courbe libre,
/// avec sa cible et sa focale. Le cadrage ne dépend que du temps écoulé : un saut dans le morceau
/// retombe sur l'image exacte.
class ShotNode : public AnimationNode, public Cued {
public:
    ShotNode(const std::string& name, Ogre::SceneManager* scene);
    ~ShotNode() override;
    void update() override;
    void restartAt(double) override { mPunch = mShake = mPunchWas = mShakeWas = 0.0f; mShakeTime = 0.0; }
    void cleanup() override;
    std::string getTypeName() const override { return "ShotNode"; }

    void cue(double late) override { ShowCamera::instance().launch(*this, late); }
    Ogre::SceneManager* getScene() const { return mScene; }
    /// Battements du passage depuis le plan d'avant ; 0 : coupe.
    double getBlend() const;
    /// Le cadrage, tant de battements après le début du plan.
    CameraPose poseAt(double beat, double seconds) const;

    /// Reprend le cadrage d'une vue : le début du plan, sa fin, ou un point de plus de la courbe.
    enum class Take { Start, End, Point };
    void takeView(const Ogre::Vector3& position, const Ogre::Vector3& direction, float lens, Take take);
    std::vector<Ogre::Vector3> getPoints() const;
    void clearPoints();

private:
    float in(const std::string& port) const { return valueOf(*this, port); }
    void set(const std::string& port, float value) { getInputs().at(port)->setValue(value); }
    void setPlace(const std::string& name, const Ogre::Vector3& place);
    Ogre::Vector3 target() const;
    /// Avancement du mouvement, de 0 à 1, selon l'accélération et la fin choisies.
    float part(double beat) const;
    Ogre::Vector3 placeAtBeat(double beat, const Ogre::Vector3& target) const;
    /// Hors des objets, sauf celui qui entoure aussi la cible (OBJ-360-233).
    Ogre::Vector3 keepOut(const Ogre::Vector3& place, const Ogre::Vector3& target) const;

    Ogre::SceneManager* mScene;
    ParamSpec mSpec;
    bool mAsked = false;                                    // entrée `activate` déjà levée
    float mPunch = 0.0f, mShake = 0.0f;                     // ce qui reste du dernier coup
    float mPunchWas = 0.0f, mShakeWas = 0.0f;
    double mShakeTime = 0.0;
};

} // namespace bbfx
