#pragma once

#include "../bbfx.h"
#include "../platform.h"
#include "Animator.h"
#include "../input/InputManager.h"
#include "../fx/Atmosphere.h"

#include <sol/sol.hpp>
#include <SDL3/SDL.h>
#include <OgreRoot.h>
#include <OgreRenderWindow.h>
#include <OgreSceneManager.h>
#include <OgreRectangle2D.h>
#include <map>
#include <memory>

namespace Ogre { class OverlaySystem; }

namespace bbfx {

class VideoExporter;
class StatsOverlay;

class Engine {
public:
    // Standard headless/REPL mode constructor (bbfx executable)
    explicit Engine(sol::state& lua);
    virtual ~Engine();
    static Engine* instance();

    /// Set renderer name override (e.g. "Direct3D11 Rendering Subsystem").
    /// Must be called before Engine construction. Empty = use platform default.
    static void setRendererOverride(const std::string& name) { sRendererOverride = name; }

    virtual void startRendering();
    void stopRendering();
    void screenshot();
    void toggleFullscreen();

    /// Gestionnaire du décor en cours (Stage) : celui du nœud qui se crée ou se calcule, sinon
    /// le décor commun.
    Ogre::SceneManager* getSceneManager() const;
    Ogre::SceneManager* getCommonScene() const { return mSceneManager; }
    /// Place de la caméra dans l'éditeur : elle y revient quand ni un plan ni un `CameraNode` ne la tient.
    static constexpr const char* kEditorPlace = "editor_cam_node";
    /// Décor d'une scène : un gestionnaire à part, avec sa caméra « MainCamera » à la place de l'éditeur.
    Ogre::SceneManager* createStageScene();
    void destroyStageScene(Ogre::SceneManager* scene);
    /// Alentours, air et mise au point d'un décor, écrits par ses nœuds.
    SceneSetting& settingOf(Ogre::SceneManager* scene) { return mSettings[scene]; }
    /// Vrai si l'air est dessiné sur l'image finie, et non par chaque matière.
    virtual bool drawsAir() const { return false; }
    /// Rectangle qui couvre l'image, pour les passes d'écran.
    Ogre::Rectangle2D& getScreenQuad();
    Ogre::RenderWindow* getRenderWindow() const;
    /// L'image montrée : celle de la fenêtre, ou du Studio, effets compris. Nulle avant la première.
    virtual Ogre::RenderTarget* getPictureTarget() const;
    /// Allume ou éteint un effet, par son nom, sur l'image entière. Faux si ce nom n'existe pas.
    virtual bool setImageEffect(const std::string& name, bool on);
    /// Enregistre l'image montrée. Lève une exception si c'est impossible.
    virtual void savePicture(const std::string& path);
    SDL_Window*         getSDLWindow()    const { return mWindow; }
    InputManager*       getInputManager() const { return mInputManager; }

    void setOfflineMode(int fps);
    void setOnlineMode();
    bool isOfflineMode() const { return getOfflineDt() > 0.0f; }
    /// Durée d'une image en mode hors ligne, 0 en temps réel.
    float getOfflineDt() const;
    void setVideoExporter(VideoExporter* exporter);
    void clearVideoExporter(VideoExporter* exporter = nullptr);

    /// À appeler pour chaque décor créé : ses shaders sont lâchés dès que le dessin est fini. OGRE garde
    /// sinon l'adresse du dernier employé ; détruit puis remplacé à la même adresse, le nouveau passait
    /// pour déjà actif et la carte dessinait avec un programme détruit. Une matière vidée de ses
    /// techniques par un changement de brume ou de lampes y est aussi remise en état.
    static void watchDrawing(Ogre::SceneManager& scene);

    /// Repères de l'éditeur (grille, poignées, contour de sélection) : les objets concernés portent ce seul bit de
    /// visibilité. Seule la vue du Studio les montre.
    static constexpr unsigned kEditorAids = 1u << 31;

protected:
    /// Le même geste par le CompositorManager d'OGRE, sur ce qui se dessine là.
    static bool setCompositor(Ogre::RenderTarget* target, const std::string& name, bool on);
    // Two-phase init constructor: SDL3 window created, OGRE deferred.
    // Used by StudioEngine to interleave SDL3 GL context creation before OGRE.
    Engine(sol::state& lua, SDL_WindowFlags extraWindowFlags, bool deferOgreInit);

    // Phase 2: OGRE init. Called immediately by the standard ctor.
    // StudioEngine calls this manually after creating the SDL3 GL context.
    void initOGRE(bool externalGLContext = false);

    /// Reprend au début la suite de nombres dont les particules tirent leur place : deux exports donnent la même image.
    static void restartChance();
    /// Le contexte que demande le Studio : OpenGL 3.3, sans les fonctions d'avant.
    static void askForOpenGL();

    void loadOgrePlugins();
    void loadResources();
    void prepareScene(Ogre::SceneManager* scene);
    /// Ce décor va disparaître avec ses caméras.
    virtual void forgetScene(Ogre::SceneManager* /*scene*/) {}
    void fillWindowParams(Ogre::NameValuePairList& params, bool externalGLContext = false);

    volatile bool mStopQueued = false;
    bool mFullscreen = false;
    sol::state& mLua;
    SDL_Window* mWindow = nullptr;
    Ogre::Root* mRoot = nullptr;
    Ogre::RenderWindow* mRenderWindow = nullptr;
    Ogre::SceneManager* mSceneManager = nullptr;
    std::unique_ptr<Ogre::Rectangle2D> mScreenQuad;
    std::map<Ogre::SceneManager*, SceneSetting> mSettings;
    Ogre::OverlaySystem* mOverlaySystem = nullptr; // possédé par Engine — détruit avant mRoot
    InputManager* mInputManager = nullptr;
    std::unique_ptr<StatsOverlay> mStatsOverlay;

    VideoExporter* mVideoExporter = nullptr;

private:
    static Engine* sInstance;
    static std::string sRendererOverride;
};

} // namespace bbfx
