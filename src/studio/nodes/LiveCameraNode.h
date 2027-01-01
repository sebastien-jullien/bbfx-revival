#pragma once

#include "../../core/Gl.h"
#include "../../core/NodeSettings.h"
#include "../../fx/OwnedTexture.h"
#include "../../video/Cameras.h"
#include "../../video/ClipOpening.h"

#include <deque>
#include <memory>
#include <string>

namespace bbfx {

/// L'image d'une caméra du PC, à relier partout où une vidéo se relie.
///
/// Elle ne filme qu'avec l'accord donné pour le projet ouvert (`Cameras::allow`). Sans caméra, sans accord, à l'export
/// et en relecture, un film prend sa place : un contenu qui veut une caméra se voit toujours.
class LiveCameraNode : public AnimationNode {
public:
    explicit LiveCameraNode(const std::string& name);
    ~LiveCameraNode() override;
    void update() override;
    void restartAt(double seconds) override;
    void cleanup() override;
    std::string getTypeName() const override { return "LiveCameraNode"; }

    enum class Showing { Nothing, Film, Camera };
    Showing getShowing() const { return mShowing; }
    /// Une caméra est montrée par l'un de ces nœuds.
    static bool isAnyLive();
    /// Secondes entre l'arrivée de l'image montrée et son envoi à la carte ; pour les essais.
    double getLag() const { return mLag; }
    /// Millisecondes passées à remettre la dernière image à la carte.
    double getSendMs() const { return mSendMs; }

private:
    using Picture = std::shared_ptr<const CameraPicture>;
    /// Ce qui a fait l'image montrée : rien n'a changé, rien n'est redessiné.
    struct Drawn {
        const void* picture = nullptr;
        float x = 0, y = 0, zoom = 0, turn = 0, light = 0, contrast = 0, colors = 0, mirror = 0;
        bool operator==(const Drawn&) const = default;
    };

    float in(const char* name) const { return valueOf(*this, name); }
    /// Remplit les listes de l'Inspecteur avec ce que les caméras offrent.
    void offer();
    CameraMode asked() const;
    /// L'image de la caméra à montrer maintenant, retard et arrêt compris ; nulle si un film prend sa place.
    Picture choose(const std::shared_ptr<CameraFeed>& feed);
    bool playFilm(float dt);
    void send(const CameraPicture& picture);
    void draw(const void* picture, int width, int height, bool fresh);
    void tell(const std::shared_ptr<CameraFeed>& feed, bool offline);

    ParamSpec mSpec;
    std::string mName;
    OwnedTexture mTexture;
    int mWidth = 0, mHeight = 0;

    unsigned mListing = 0;
    std::string mOffered;               // caméra dont les tailles sont proposées
    std::deque<Picture> mPast;          // la plus ancienne est celle qu'on montre
    double mUntil = 0.0;                // heure montrée, tenue par l'arrêt sur image
    Picture mSent;
    double mLag = 0.0, mSendMs = 0.0;
    gl::Texture mFirst, mColours;
    GLuint mBuffer = 0;

    std::unique_ptr<TheoraClip> mClip;
    ClipOpening mOpening;
    std::string mFilm;
    double mFilmTime = 0.0;
    double mFilmAt = 0.0;               // place montrée du film, tenue par l'arrêt sur image ; à part de l'heure de la caméra
    bool mFilmSet = true;               // faux : à reprendre, même arrêté

    Drawn mDrawn;
    Showing mShowing = Showing::Nothing;
    CameraFeed::State mSaid = CameraFeed::State::Off;
    bool mToldFilm = false;
    int mTelling = 0;
    gl::Program mProgram{"camera.frag"};
};

} // namespace bbfx
