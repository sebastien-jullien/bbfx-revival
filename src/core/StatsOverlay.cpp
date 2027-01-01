#include "StatsOverlay.h"
#include <OgreResourceGroupManager.h>
#include <iomanip>
#include <sstream>
#include <utility>

namespace bbfx {

StatsOverlay* StatsOverlay::sInstance = nullptr;

StatsOverlay::StatsOverlay() {
    assert(!sInstance);
    sInstance = this;

    auto& overlayMgr = Ogre::OverlayManager::getSingleton();

    // Create overlay
    mOverlay = overlayMgr.create("BBFx/StatsOverlay");

    // Create container panel
    auto* panel = static_cast<Ogre::OverlayContainer*>(
        overlayMgr.createOverlayElement("Panel", "BBFx/StatsPanel"));
    panel->setMetricsMode(Ogre::GMM_PIXELS);
    panel->setPosition(10, 10);
    panel->setDimensions(200, 40);

    // Create text element
    mFpsText = static_cast<Ogre::TextAreaOverlayElement*>(
        overlayMgr.createOverlayElement("TextArea", "BBFx/StatsText"));
    mFpsText->setMetricsMode(Ogre::GMM_PIXELS);
    mFpsText->setPosition(0, 0);
    mFpsText->setDimensions(200, 40);
    mFpsText->setCharHeight(16);
    mFpsText->setColour(Ogre::ColourValue::White);
    mFpsText->setCaption("FPS: ---");

    panel->addChild(mFpsText);
    mOverlay->add2D(panel);
    mOverlay->setZOrder(500);
    // Start hidden
    mOverlay->hide();
}

StatsOverlay::~StatsOverlay() {
    if (mOverlay) {
        auto& overlayMgr = Ogre::OverlayManager::getSingleton();
        overlayMgr.destroy(mOverlay);
        // destroy(overlay) ne détruit PAS les OverlayElements ajoutés → fuite.
        // On les détruit explicitement (enfant d'abord, puis le conteneur).
        if (overlayMgr.hasOverlayElement("BBFx/StatsText"))
            overlayMgr.destroyOverlayElement("BBFx/StatsText");
        if (overlayMgr.hasOverlayElement("BBFx/StatsPanel"))
            overlayMgr.destroyOverlayElement("BBFx/StatsPanel");
        mFpsText = nullptr;
        mOverlay = nullptr;
    }
    sInstance = nullptr;
}

StatsOverlay* StatsOverlay::instance() {
    return sInstance;
}

void StatsOverlay::toggle() {
    if (mVisible) hide(); else show();
}

void StatsOverlay::show() {
    mVisible = true;
    if (mFpsText) mFpsText->setFontName(overlayFont());
    if (mOverlay) mOverlay->show();
}

void StatsOverlay::hide() {
    mVisible = false;
    if (mOverlay) mOverlay->hide();
}

bool StatsOverlay::isVisible() const {
    return mVisible;
}

void StatsOverlay::update() {
    const auto now = std::chrono::steady_clock::now();
    const float seconds = std::chrono::duration<float>(now - std::exchange(mBefore, now)).count();
    if (!mVisible || seconds > 5.0f) return;        // cachée, ou première image

    mAccumTime += seconds;
    mFrameCount++;
    mLastFrameTime = seconds;

    // Update display at least every second
    if (mAccumTime >= 1.0f) {
        mLastFps = static_cast<float>(mFrameCount) / mAccumTime;
        mAccumTime = 0.0f;
        mFrameCount = 0;

        if (mFpsText) {
            std::ostringstream ss;
            ss << "FPS: " << static_cast<int>(mLastFps)
               << "  (" << std::fixed << std::setprecision(1)
               << (mLastFrameTime * 1000.0f) << " ms)";
            mFpsText->setCaption(ss.str());
        }
    }
}

const std::string& overlayFont() {
    static const std::string name = "BBFx/Overlay";
    const auto& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    auto& fonts = Ogre::FontManager::getSingleton();
    if (!fonts.getByName(name, group)) {
        const auto font = fonts.create(name, group);
        font->setType(Ogre::FT_TRUETYPE);
        font->setSource("SpaceGrotesk.ttf");      // resources/pack/fonts, nommé par resources.cfg
        font->setTrueTypeSize(24);
        font->setTrueTypeResolution(96);
        font->addCodePointRange({32, 126});
        font->addCodePointRange({160, 255});
    }
    return name;
}

} // namespace bbfx
