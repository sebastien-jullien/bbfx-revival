#pragma once

#include "../core/Engine.h"
#include "OutputManager.h"
#include "../fx/OwnedTexture.h"
#include "../fx/PostProcessStack.h"
#include "../core/Stage.h"
#include "render/HdrChain.h"
#include "render/StageLight.h"
#include <OgreTexture.h>
#include <OgreRenderTexture.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <map>
#include <memory>

namespace bbfx {

/// Engine subclass for bbfx-studio.
///
/// Differences from headless Engine:
///  - SDL3 window created with SDL_WINDOW_OPENGL so SDL3 owns the GL context.
///  - OGRE initialized with currentGLContext=true (uses SDL3's GL context).
///  - OGRE renders to an off-screen RenderTexture rather than the main window.
///  - startRendering() runs the combined ImGui + OGRE loop.
///  - SDL_GL_SwapWindow called manually at the end of each frame.
class StudioEngine : public Engine {
public:
    explicit StudioEngine(sol::state& lua);
    ~StudioEngine() override;

    // ── RenderTexture API (used by ViewportPanel) ─────────────────────────────
    void initRenderTexture(uint32_t width, uint32_t height);
    void resizeRenderTexture(uint32_t width, uint32_t height);
    /// Dessine le décor montré, ou les deux d'un passage, puis les effets d'image. `keep` : l'image compte pour les effets de
    /// traînée ; faux quand la même image est redessinée.
    void updateRenderTarget(bool keep = true);
    /// Dessine ce décor en petit, sans le montrer : ses matières et ses modèles sont alors prêts.
    void drawHidden(const std::shared_ptr<Stage>& stage);
    /// Image montrée partout, effets compris : vue du Studio, mode Performance, sorties, captures, export.
    Ogre::TexturePtr getShownImage() const;
    /// Même image, pour ImGui::Image().
    ImTextureID getRenderTextureID() const;
    uint32_t getRenderWidth() const { return mRTWidth; }
    uint32_t getRenderHeight() const { return mRTHeight; }
    /// Impose la taille du rendu pendant un export ; 0, 0 la rend à la fenêtre.
    void lockRenderSize(uint32_t width, uint32_t height);
    /// Joue à pas fixe, aussi vite que le PC le peut : un export, une partie rejouée. Rien n'attend l'écran.
    void playFixed(int fps);
    /// Rend l'horloge du PC et la cadence de l'écran.
    void playLive();
    /// Enregistre l'image déjà rendue, effets d'écran compris. Lève une exception en cas d'échec.
    /// Octets rouge, vert et bleu de l'image finie, telle qu'elle vient d'être dessinée.
    std::vector<unsigned char> copyFrame() const;
    void saveFrame(const std::string& path);
    /// Capture the current RenderTexture contents to a PNG file.
    bool captureFrame(const std::string& path);
    /// Dessine la scène et rend ses pixels RVB. Vide si rien n'est prêt.
    std::vector<unsigned char> readFrame(int& width, int& height);
    SDL_GLContext getGLContext() const { return mGLContext; }
    Ogre::RenderTarget* getPictureTarget() const override;
    bool setImageEffect(const std::string& name, bool on) override;
    void savePicture(const std::string& path) override { saveFrame(path); }

    // ── Rendu final du projet ──
    /// Rendu à grande plage de lumière, avec ses réglages. Sans lui, l'image est celle de la 3.5.
    void setHdr(bool on);
    bool isHdr() const { return mHdr; }
    bool drawsAir() const override { return mHdr; }
    StageLight& getStageLight() { return mStageLight; }
    Look& getLook() { return mLook; }

    /// Fait avancer les effets animés de tous les décors.
    void advanceEffects(float dt);
    /// Remet l'horloge des effets à cet instant et oublie les images d'avant : le même passage redonne la même image.
    void startEffects(float seconds);

private:
    SDL_GLContext mGLContext = nullptr;

    /// Un décor dessiné, et de quoi lui passer ses effets.
    struct StageImage {
        explicit StageImage(const std::string& name) : name(name), buffers(name + "_Effects") {}
        std::string name;
        OwnedTexture scene;
        OwnedTexture depth;             // rendu classique : copie de la profondeur, si un effet la demande
        ImageDepth measured;            // distance des points de `scene`
        ImageBuffers buffers;
        std::weak_ptr<Stage> stage;     // celui dont `buffers` garde l'image précédente
        bool common = true;             // le décor commun
        HdrHistory history;
        unsigned drawn = 0;             // numéro de la dernière image où il a été dessiné
        void release() { measured = {}; scene.release(); depth.release(); buffers.release(); history.release(); }
    };
    /// Un point de vue sur le spectacle : ses images, ses effets et ce qu'il garde d'une image à l'autre.
    struct Sight {
        explicit Sight(const std::string& name)
            : name(name), images{StageImage(name + "RenderTexture"), StageImage(name + "LeavingTexture")}, master(name + "Master"), chain(name + "Hdr") {}
        ~Sight() { release(); }
        void release();
        std::string name;
        StageImage images[2];
        OwnedTexture mixed;             // les deux décors d'un passage, mélangés
        ImageBuffers master;
        HdrChain chain;
        unsigned composed = 0;          // images composées pour ce point de vue
    };
    Sight mSight{"Studio"};                                 // l'image commune
    std::map<int, std::unique_ptr<Sight>> mZoneSights;      // par sortie dont la zone a sa caméra
    StageImage mWarmingImage{"StudioWarmingTexture"};
    Ogre::TexturePtr mShownImage;
    bool mAidsShown = true;

    bool mHdr = false;
    Look mLook;
    void forgetScene(Ogre::SceneManager* scene) override;

    HdrChain mWarmingChain{"StudioWarmingHdr"};
    StageLight mStageLight;
    float mTime = 0.0f, mDt = 0.0f;

    /// Image réservée à ce décor, en laissant à l'autre la sienne.
    static StageImage& imageOf(Sight& sight, const std::shared_ptr<Stage>& stage, const StageImage* other);
    /// Relève la distance des points de l'image qui vient d'être dessinée.
    void measure(StageImage& image, const HdrChain& chain, const Ogre::Camera& camera);
    Ogre::TexturePtr drawStage(const std::shared_ptr<Stage>& stage, StageImage& image, HdrChain& chain, uint32_t width, uint32_t height, bool keep);
    Ogre::TexturePtr mixStages(OwnedTexture& mixed, const std::string& name, const Stages::Mix& mix, const Ogre::TexturePtr& leaving, const Ogre::TexturePtr& coming);
    /// Le décor montré, ou les deux d'un passage, puis les effets de l'image finie.
    Ogre::TexturePtr compose(Sight& sight, uint32_t width, uint32_t height, bool keep);
    /// Donne leur image aux sorties dont la zone a sa propre caméra.
    void drawZones();

    uint32_t mRTWidth = 1280;
    uint32_t mRTHeight = 720;
    uint32_t mLockedWidth = 0, mLockedHeight = 0;

    // ── Output Manager (v3.4 — replaces dual output v3.3) ──────────────────
public:
    /// Backward-compatible v3.3 API — delegates to OutputManager slot 0.
    bool openOutputWindow(int width = 1920, int height = 1080);
    void closeOutputWindow();
    bool isOutputOpen() const;
    void toggleOutputFullscreen();
    void setOutputResolution(int w, int h);
    void updateOutputTarget();

    /// Montre à qui travaille les repères de l'éditeur (`kEditorAids`) ; le public ne les voit jamais.
    void showEditorAids(bool show) { mAidsShown = show; }
    /// Vrai si une fenêtre de sortie montre l'image en ce moment.
    bool hasAudience() const;

    /// Access the OutputManager for multi-output (v3.4).
    OutputManager* getOutputManager() { return mOutputManager.get(); }

    /// Caméra du décor qui est à l'image.
    Ogre::Camera* getShownCamera() const;

    /// Effets du décor en cours (Stage) ; ceux du décor commun s'appliquent à l'image finie.
    PostProcessStack* getPostProcessStack() {
        const auto& stage = Stage::current();
        return stage ? &stage->getEffects() : mPostProcessStack.get();
    }

private:
    std::unique_ptr<OutputManager> mOutputManager;
    std::unique_ptr<PostProcessStack> mPostProcessStack;
};

} // namespace bbfx
