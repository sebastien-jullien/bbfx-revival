#pragma once

#include "../bbfx.h"
#include "../platform.h"
#include "Animator.h"
#include "../input/InputManager.h"

#include <sol/sol.hpp>
#include <SDL3/SDL.h>
#include <OgreRoot.h>
#include <OgreRenderWindow.h>
#include <OgreSceneManager.h>

namespace Ogre { class OverlaySystem; }

namespace bbfx {

class VideoExporter;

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

    Ogre::SceneManager* getSceneManager() const;
    Ogre::RenderWindow* getRenderWindow() const;
    /// Là où la scène est dessinée : la fenêtre, ou l'image du Studio.
    virtual Ogre::RenderTarget* getPictureTarget() const;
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
    /// pour déjà actif et la carte dessinait avec un programme détruit.
    static void releaseShadersAfterDrawing(Ogre::SceneManager& scene);

protected:
    // Two-phase init constructor: SDL3 window created, OGRE deferred.
    // Used by StudioEngine to interleave SDL3 GL context creation before OGRE.
    Engine(sol::state& lua, SDL_WindowFlags extraWindowFlags, bool deferOgreInit);

    // Phase 2: OGRE init. Called immediately by the standard ctor.
    // StudioEngine calls this manually after creating the SDL3 GL context.
    void initOGRE(bool externalGLContext = false);

    void loadOgrePlugins();
    void loadResources();
    void fillWindowParams(Ogre::NameValuePairList& params, bool externalGLContext = false);

    volatile bool mStopQueued = false;
    bool mFullscreen = false;
    sol::state& mLua;
    SDL_Window* mWindow = nullptr;
    Ogre::Root* mRoot = nullptr;
    Ogre::RenderWindow* mRenderWindow = nullptr;
    Ogre::SceneManager* mSceneManager = nullptr;
    Ogre::OverlaySystem* mOverlaySystem = nullptr; // possédé par Engine — détruit avant mRoot
    InputManager* mInputManager = nullptr;

    VideoExporter* mVideoExporter = nullptr;

private:
    static Engine* sInstance;
    static std::string sRendererOverride;
};

} // namespace bbfx
