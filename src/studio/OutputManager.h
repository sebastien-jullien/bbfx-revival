#pragma once

#include "CoveringPart.h"
#include "PictureSize.h"
#include "WarpProfile.h"
#include "BlendProfile.h"
#include "GridWarpProfile.h"
#include <OgreTexture.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <optional>
#include <utility>

namespace bbfx { class TextureShareSender; }

namespace bbfx { class SurfaceMap; struct Zone; }

namespace bbfx {

/// Live state for the WarpWizard test pattern overlay (v3.4 Lot D).
/// Set by WarpWizard, consumed by OutputManager::renderTestPattern().
struct TestPatternState {
    bool  active       = false;
    float clickedPoints[8] = {}; ///< Up to 4 clicked points (x,y pairs, normalised 0-1)
    int   numClicked   = 0;      ///< How many clicks recorded so far (0-4)
};

/// Represents a single output display (projector window).
struct OutputSlot {
    int id = -1;
    SDL_Window* window = nullptr;       ///< Non-Windows platforms (or nullptr on Win32)
#ifdef _WIN32
    void* nativeHWND = nullptr;         ///< HWND — native Win32 output window
    void* nativeDC   = nullptr;         ///< HDC  — device context for wglMakeCurrent
#endif
    Ogre::TexturePtr texture;           ///< image à elle, vue par la caméra de sa zone ; vide : l'image commune
    uint32_t width = 1920;
    uint32_t height = 1080;
    int monitorIndex = -1;
    bool fullscreen = false;

    // ── Warp (v3.4) ──────────────────────────────────────────────────
    WarpProfile warpProfile;
    bool warpEnabled = false;

    // ── Blend (v3.4) ─────────────────────────────────────────────────
    BlendProfile blendProfile;
    bool blendEnabled = false;

    /// Ce qu'un nœud (WarpNode, BlendNode) impose à la place du réglage fait à la main, tant qu'il est allumé. Jamais enregistré.
    std::optional<WarpProfile> drivenWarp;
    std::optional<BlendProfile> drivenBlend;
    const WarpProfile& shownWarp() const { return drivenWarp ? *drivenWarp : warpProfile; }
    const BlendProfile& shownBlend() const { return drivenBlend ? *drivenBlend : blendProfile; }

    // ── WarpWizard test pattern (v3.4 Lot D) ─────────────────────────
    TestPatternState testPattern;

    // ── Surface zone linkage (v3.4 Lot E) ────────────────────────────
    int zoneId = -1; ///< Assigned zone id (-1 = unassigned, use main camera)

    // ── Grid Warp (v3.4 Lot K) ───────────────────────────────────────
    GridWarpProfile gridWarpProfile;
    bool            gridWarpEnabled = false;

    // ── Visibility (v3.5.1 — MasterView toggle) ──────────────────────
    bool visible = true; ///< Whether the output window is shown (default: visible)

    // ── Texture sharing output (v3.4 Lot H, cross-platform Lot N) ──────
    bool                              textureShareEnabled = false;
    std::string                       textureShareSourceName; ///< defaults to "BBFx Output <id>"
    std::unique_ptr<TextureShareSender> textureSender;         ///< lazily created via factory

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);
};

/// Manages N independent output windows, each with its own SDL_Window and OGRE RenderTexture.
/// Replaces the single-output code in StudioEngine (v3.3 → v3.4 refactor).
class OutputManager {
public:
    explicit OutputManager(SDL_GLContext sharedContext, SDL_Window* mainWindow);
    ~OutputManager();

    /// Create a new output window at the specified resolution. Returns the slot id.
    int addOutput(int width, int height);
    /// Destroy an output window by id.
    void removeOutput(int id);

    /// Get a slot by id (nullptr if not found).
    OutputSlot* getSlot(int id);
    const OutputSlot* getSlot(int id) const;
    /// Get all slots.
    const std::vector<OutputSlot>& getAllSlots() const { return mSlots; }
    /// Number of active outputs.
    int count() const { return static_cast<int>(mSlots.size()); }

    /// Render all output windows (MakeCurrent, update RT, SwapWindow for each).
    void updateAll();

    /// Set the monitor for a given output slot.
    void setMonitor(int id, int monitorIndex);
    /// Change la taille d'une sortie. Identifiant, warp, fondu, zones et partage sont gardés.
    void setResolution(int id, int w, int h);
    /// Toggle fullscreen for a given output slot.
    void toggleFullscreen(int id);

    /// Enable QuadWarp compositor on a slot.
    void enableWarp(int id);
    /// Disable QuadWarp compositor on a slot.
    void disableWarp(int id);
    /// Reset all warps to identity (PANIC).
    void resetAllWarps();

    /// Enable EdgeBlend compositor on a slot (inserted before QuadWarp).
    void enableBlend(int id);
    /// Disable EdgeBlend compositor on a slot.
    void disableBlend(int id);
    /// Reset all blend profiles to default (PANIC).
    void resetAllBlends();

    /// Déformations, grilles et bords fondus des sorties et des zones : ce qu'un geste change, et qu'une annulation rend.
    struct Projection {
        struct Output { int id; WarpProfile warp; GridWarpProfile grid; BlendProfile blend; bool warpOn, gridOn, blendOn; bool operator==(const Output&) const = default; };
        struct Area { int id, output; WarpProfile warp, outputWarp; BlendProfile blend, outputBlend; bool warpOn, outputWarpOn, blendOn, outputBlendOn; bool operator==(const Area&) const = default; };
        std::vector<Output> outputs;
        std::vector<Area> zones;
        bool operator==(const Projection&) const = default;
        /// Les mêmes sorties et les mêmes zones.
        bool sameThings(const Projection& other) const;
    };
    Projection getProjection() const;
    void setProjection(const Projection& wanted);

    /// Clic ou Échap reçus par la fenêtre d'une sortie depuis la dernière fois ; place de 0 à 1 depuis le haut à gauche.
    struct Input { int slot; bool escape; float x, y; };
    std::vector<Input> takeInput() { return std::exchange(mInput, {}); }
    void noteInput(void* window, bool escape, int x, int y);
    /// La fenêtre d'une sortie vient d'être fermée par le bureau : la sortie est masquée.
    void noteClosed(const SDL_Window* window);

    /// Auto-blend suggestion result.
    struct BlendSuggestion {
        int slotA, slotB;
        bool horizontal; // true = left/right adjacency, false = top/bottom
        float overlapFraction = 0.15f; // suggested blend width as fraction
    };
    struct Screen { int slot; SDL_Rect bounds; };
    /// Les paires qui partagent un bord : `slotA` est à gauche, ou au-dessus.
    static std::vector<BlendSuggestion> sideBySide(const std::vector<Screen>& screens);
    /// Detect pairs of outputs on adjacent monitors and suggest blend widths.
    std::vector<BlendSuggestion> detectAdjacentOutputs() const;

    /// Rectangle occupé à l'écran par la fenêtre d'une sortie (vide tant qu'elle n'est pas créée).
    static SDL_Rect windowRect(const OutputSlot& slot);
    /// Partie de l'image que cette sortie montre, origine en haut à gauche : sa zone, ou l'image entière
    /// sans la déformer.
    CoveringPart shownPart(const OutputSlot& slot) const;
    /// Taille de la plus grande sortie qui montre l'image commune ; zéro sans sortie.
    PictureSize largestOutput() const;
    /// Sortie plus fine que l'image qu'elle reçoit : elle l'agrandit, donc l'adoucit (OBJ-362-103).
    struct SoftOutput { int id; PictureSize picture, output; };
    std::vector<SoftOutput> softOutputs() const;
    /// L'image que cette sortie projette, en rouge, vert, bleu, du haut vers le bas.
    std::vector<unsigned char> readOutput(int id, int& width, int& height);

    /// L'image d'où cette sortie tire la sienne, pour ImGui.
    ImTextureID getTextureID(const OutputSlot& slot) const;
    const Ogre::TexturePtr& pictureOf(const OutputSlot& slot) const { return slot.texture ? slot.texture : mSourceTexture; }
    /// La zone de cette sortie, ou rien.
    Zone* zoneOf(const OutputSlot& slot) const;

    /// Attach a SurfaceMap for zone camera lookup during rendering.
    void setSurfaceMap(SurfaceMap* sm) { mSurfaceMap = sm; }
    SurfaceMap* getSurfaceMap() const  { return mSurfaceMap; }

    /// Set the source OGRE texture whose GL ID is blitted to all output windows.
    /// Typically the StudioEngine's main RenderTexture.
    void setSourceTexture(const Ogre::TexturePtr& tex) { mSourceTexture = tex; }
    const Ogre::TexturePtr& getSourceTexture() const { return mSourceTexture; }

    /// Enable GridWarp compositor on a slot (v3.4 Lot K).
    void enableGridWarp(int id);
    /// Disable GridWarp compositor on a slot.
    void disableGridWarp(int id);
    /// Reset all grid warps to identity (PANIC extension).
    void resetAllGridWarps();

    /// Relie une zone à une sortie, qui n'en montre qu'une ; -1 : à aucune.
    void assignZone(int zoneId, int slotId);
    /// Délie puis supprime une zone.
    void removeZone(int zoneId);
    /// Pose sur la sortie d'une zone la déformation de cette zone, ou lui rend la sienne.
    void setZoneWarp(Zone& zone, bool on, const WarpProfile& profile);
    void setZoneBlend(Zone& zone, bool on, const BlendProfile& profile);
    /// Ce qu'on vient de régler sur une sortie passe à la zone qu'elle montre, si celle-ci a son propre réglage.
    void tellZones(const Projection& before);

    /// Show / hide an output window (v3.5.1 — MasterView toggle).
    void setOutputVisible(int id, bool visible);

    /// Enable / disable texture sharing on a slot (v3.4 Lot H, cross-platform Lot N).
    void enableTextureShare(int id, const std::string& sourceName = "");
    void disableTextureShare(int id);

    /// JSON serialisation for project save/load.
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j, std::vector<std::string>* problems = nullptr);

private:
    SurfaceMap* mSurfaceMap = nullptr;      ///< Optional, for zone camera lookup (Lot E)
    Ogre::TexturePtr mSourceTexture;        ///< Main scene texture to blit (set by StudioEngine)
    SDL_GLContext mSharedGLContext = nullptr;
    SDL_Window* mMainWindow = nullptr;
    int mNextId = 0;
    std::vector<OutputSlot> mSlots;
    std::vector<Input> mInput;

    // ── Blit shader: draws OGRE RenderTexture onto output windows ───
    unsigned int mBlitProg = 0;
    unsigned int mBlitVAO  = 0;

    /// Place la fenêtre : tout l'écran choisi en plein écran, sinon à sa taille dans son coin.
    void placeWindow(const OutputSlot& slot);

    void initBlitGL();
    /// Dessine cette sortie dans sa fenêtre, ou dans une texture à soi.
    void blitToWindow(const OutputSlot& slot, unsigned int glTexId, unsigned int framebuffer = 0);

#ifdef _WIN32
    /// Create a native Win32 output window (bypasses SDL_CreateWindow which
    /// corrupts AMD driver GL FBO state).  Sets pixel format for GL rendering.
    bool createNativeOutputWindow(OutputSlot& slot);
    /// Destroy a native Win32 output window.
    void destroyNativeOutputWindow(OutputSlot& slot);
    /// Make the native output window's DC current for GL rendering.
    bool makeNativeWindowCurrent(OutputSlot& slot);
    /// Swap buffers on the native output window.
    void swapNativeWindow(OutputSlot& slot);
    /// Restore the main window GL context after rendering to native output.
    void restoreMainContext();
    void* mMainDC = nullptr; ///< HDC of the main SDL window (cached for wglMakeCurrent)
    static bool sWndClassRegistered;
#endif

    // ── WarpWizard test pattern GL resources (v3.4 Lot D) ───────────
    unsigned int mTestPatternProg = 0; ///< GL shader program
    unsigned int mTestPatternVAO  = 0; ///< Fullscreen quad VAO
    unsigned int mTestPatternVBO  = 0; ///< Fullscreen quad VBO

    /// Lazily compile and link the test pattern GL3.3 program.
    void initTestPatternGL();

    /// Render the test pattern overlay for a slot into the current GL context.
    /// Must be called with the slot's GL context already current.
    void renderTestPattern(const OutputSlot& slot);
};

} // namespace bbfx
