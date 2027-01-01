#pragma once

#include "../bbfx.h"
#include <OgreOverlay.h>
#include <OgreOverlayManager.h>
#include <OgreOverlayContainer.h>
#include <OgreTextAreaOverlayElement.h>
#include <OgreFontManager.h>

#include <chrono>

#include <string>

namespace bbfx {

class StatsOverlay {
public:
    StatsOverlay();
    ~StatsOverlay();
    static StatsOverlay* instance();

    void toggle();
    void show();
    void hide();
    bool isVisible() const;
    /// Une fois par image dessinée : compte la vraie durée, et non `dt`, plafonné.
    void update();

private:
    static StatsOverlay* sInstance;
    Ogre::Overlay* mOverlay = nullptr;
    Ogre::TextAreaOverlayElement* mFpsText = nullptr;
    bool mVisible = false;
    std::chrono::steady_clock::time_point mBefore;      // l'image d'avant
    float mAccumTime = 0.0f;
    int mFrameCount = 0;
    float mLastFps = 0.0f;
    float mLastFrameTime = 0.0f;
};

/// La police des textes posés sur l'image, créée au premier usage : sans police, OGRE n'écrit aucune lettre.
const std::string& overlayFont();

} // namespace bbfx
