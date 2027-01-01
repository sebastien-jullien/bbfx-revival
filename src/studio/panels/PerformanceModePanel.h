#pragma once
#include <string>
#include <vector>
#include <array>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <imgui.h>
#include <sol/forward.hpp>
#include "../DagSnapshot.h"
#include "../LightRig.h"
#include <nlohmann/json.hpp>
#include "../ZoneSnapshot.h"
#include "LightDeskBar.h"

namespace Ogre { class Camera; }
namespace bbfx { class StudioEngine; class SurfaceMap; class OutputManager; class CompoundCommand; }

namespace bbfx {

class AnimationNode;
struct MidiLearnTarget;

/// Entrée d'un nœud proposée à un fader, avec sa course.
struct FaderInput {
    std::string port;
    float min = 0.0f, max = 1.0f, value = 0.0f;
};

/// Performance Mode (F5): fullscreen viewport, trigger grid, faders, VU meters, BPM overlay, panic.
class PerformanceModePanel {
public:
    /// Vrai si une piste de la timeline conduit cette entrée en ce moment.
    std::function<bool(const std::string& node, const std::string& port)> isDriven;
    explicit PerformanceModePanel(sol::state& lua);

    /// `beside` : largeur laissée libre à droite, pour une fenêtre posée à côté.
    void render(StudioEngine* engine, float beside = 0.0f);
    /// Coin en bas à droite de l'image du spectacle.
    ImVec2 getViewCorner() const { return mViewCorner; }

    /// Nouvelle scène : déclencheurs d'office, plus de faders, de clichés, de fondu ni de macro.
    void reset();

    /// Callback for recording fader values to automation
    using RecordValueCb = std::function<void(const std::string& nodeName,
        const std::string& portName, float value, float beat)>;
    void setRecordValueCallback(RecordValueCb cb) { mRecordValueCb = std::move(cb); }
    void setRecordingState(bool rec, float beat) { mIsRecording = rec; mCurrentBeat = beat; }

    /// À chaque image, mode Performance affiché ou non : macros, presets attendus et fondu A/B.
    /// `played` : battements joués par cette image, zéro en pause.
    void update(float beat, float played);

    /// Mémorise la scène comme état de repos, celui que PANIC rend (OBJ-353-501).
    void captureRest();
    /// Vrai si un pad, un accord, une macro ou le fondu a la main sur la scène.
    bool isLive() const;
    /// Retour à l'état de repos : fondu, macro, accords et pads éteints sur toutes les pages,
    /// nœuds chargés par les pads retirés. Un seul geste, annulable (OBJ-353-502 à 504).
    std::unique_ptr<CompoundCommand> panicCommand(const std::string& title);
    void setPanicCallback(std::function<void()> cb) { mPanicFn = std::move(cb); }

private:
    void renderTriggerGrid();
    void renderFaders();
    void renderVUMeters();
    void renderBPMOverlay();
    void renderPanicButton();

    sol::state& mLua;
    StudioEngine* mCurrentEngine = nullptr;

    struct FaderSlot {
        std::string nodeName;
        std::string portName;
        float value = 0.0f;
        float minVal = 0.0f;
        float maxVal = 1.0f;
        /// Nom d'une commande de la scène à l'image, prêtée tant que le fader n'est attribué à rien.
        std::string lent;
    };
    FaderSlot mFaders[8];
    /// Prête aux faders libres les commandes (`ControlsNode`) de ce qui est à l'image.
    void lendControls();
    int mHoveredFader = -1;
    int mChosenFader = 0;           // fader que les flèches du clavier poussent
    static MidiLearnTarget midiTarget(const char* type, int index);
    /// « CC 7 ch 1 », ou rien si la cible n'est reliée à aucun contrôle.
    static std::string midiSource(const MidiLearnTarget& target);
    static void toggleFaderLearn(int index);
    void writeFader(const FaderSlot& fader, bool record);
    /// Entrées d'un nœud qu'on a envie de pousser en direct.
    static std::vector<FaderInput> mainInputs(AnimationNode& node);
    RecordValueCb mRecordValueCb;
    bool mIsRecording = false;
    float mCurrentBeat = 0.0f;

    std::array<float, 5> mBands{};      ///< les barres de niveau, de l'infra à l'air, de 0 à 1

    struct TriggerSlot {
        std::string label;
        std::string action;     // "chord:X", "enable:X", "disable:X", "compositor:X"
        bool momentary = false; // true = active on press, off on release
        float hue = 0.0f;      // HSV hue 0-1 for button color
        bool active = false;    // current state
        std::vector<int> presetInstances; // copies de presets chargées par ce déclencheur
        std::vector<std::string> macroActions; // v3.2.5: multi-action sequence (empty = single action)
        bool held = false;      // tenu par un contrôleur
        bool mine = false;      // allumé par l'appui en cours sur ce pad : lui seul l'éteint quand on le lâche
        int drawn = -1;         // dernière image d'ImGui où il a été dessiné
        PortValues before;      // valeurs que ce pad a remplacées, rendues au deuxième appui
    };

    // MacroRunner state machine for deferred execution of macro sequences
    struct MacroRunner {
        std::vector<std::string> pendingActions;
        int currentIndex = 0;
        float left = 0.0f;          // battements à attendre avant la ligne suivante
        bool running = false;
        int page = -1, slot = -1;   // déclencheur qui a lancé la macro
        LightRig::By by = LightRig::By::person;     // et qui l'a pressé
        void start(const std::vector<std::string>& actions, int fromPage, int fromSlot) {
            page = fromPage;
            slot = fromSlot;
            pendingActions = actions;
            currentIndex = 0;
            running = true;
            left = 0.0f;
            by = LightRig::instance().getBy();
        }
        void cancel() { running = false; pendingActions.clear(); currentIndex = 0; }
    };
    MacroRunner mMacroRunner;

public:
    LightDeskBar& getLightDesk() { return mLightDesk; }
    /// Pose ces actions sur les pads libres, de la page montrée puis des suivantes, et en ajoute une s'il le faut : un projet neuf a sa
    /// première page pleine. Un seul Ctrl+Z les retire. Rend la page où se trouve la première, comptée depuis 1, et la montre.
    int putOnFreePads(const std::vector<std::string>& actions);
    bool isOnPad(const std::string& action) const;          ///< sur n'importe quelle page

    // Auto-assign (v3.2.5)
    void autoAssignFaders(const std::vector<std::string>& nodeNames);
    /// Auto-assign all DAG nodes' heuristic ports to empty faders
    void autoAssignAllFaders();
private:

    // Preset wheel (v3.2.5)
    std::vector<std::string> mWheelPresets;
    int mWheelSelection = 0;
    std::vector<int> mWheelInstances;   ///< copies chargées par la roue, que PANIC retire
    void renderPresetWheel();
    LightDeskBar mLightDesk;
    void lightMenu(TriggerSlot& trig);
    /// Un pad qui rend compte d'un état le montre à chaque image, d'où que vienne le geste.
    void followStates();
    std::vector<std::array<TriggerSlot, 16>> mTriggerPages;
    int mCurrentTriggerPage = 0;

    /// Presets demandés dont on attend l'arrivée pour leur donner des faders.
    std::vector<int> mAwaitedPresets;
    void followAwaitedPresets();
    void press(TriggerSlot& trig, bool pressed);
    void strike(TriggerSlot& trig);                     // l'appui sur un pad qui n'est pas « Momentary »
    static bool isLight(const TriggerSlot& trig);       // il commande le pupitre, et rien d'autre
    void activateTrigger(TriggerSlot& trig);
    void deactivateTrigger(TriggerSlot& trig);

    std::function<void()> mPanicFn;
    void advanceMacro(float played);

    DagSnapshot mRestSnapshot;      ///< état de repos, vide tant qu'aucune scène n'est chargée
    bool mFadeAtRest = false;       ///< le fondu était allumé quand le repos a été relevé, à la place mRestFade
    float mRestFade = 0.0f;

    // Chord snapshots: chord name → DAG state
    std::map<std::string, DagSnapshot> mChordSnapshots;
    std::vector<std::string> mChordOrder;       ///< accords allumés, dans l'ordre où ils sont venus
    void leaveChord(const std::string& name);

    // Zone snapshots: chord name → zone warp/blend + camera state (v3.4 Lot O)
    std::map<std::string, ZoneSnapshot> mChordZoneSnapshots;
    /// Surfaces et caméra telles qu'elles étaient avant que le spectacle les déplace, une fois par scène touchée ; vide : rien n'a bougé.
    std::list<ZoneSnapshot> mRestZones;
    struct Stage {
        SurfaceMap* map = nullptr;
        OutputManager* outputs = nullptr;
        Ogre::Camera* camera = nullptr;
        explicit operator bool() const { return map != nullptr; }
    };
    /// Les surfaces, et la caméra de cette scène ; un nom vide : celle du décor commun.
    Stage stage(const std::string& scene) const;
    /// Le repos de cette scène, relevé la première fois qu'on y touche.
    const ZoneSnapshot& restOf(const std::string& scene);
    void moveZones(const ZoneSnapshot& a, const ZoneSnapshot& b, float t);
    void restZones();

    // ── Fondu A/B ──────────────────────────────────────────────────────
    /// Un côté du fondu : un état de la scène, ou un preset dont les nœuds n'apparaissent
    /// qu'en allant vers ce côté.
    struct FadeSide {
        std::string name = "(empty)";
        DagSnapshot dag;
        ZoneSnapshot zones;
        int preset = 0;         ///< copie chargée pour ce côté
        bool empty() const { return dag.empty(); }
    };
    FadeSide mSides[2];
    float mCrossfadePos = 0.0f;
    float mAppliedPos = -1.0f;  ///< dernière position posée sur la scène (-1 : à reposer)
    bool mCrossfadeActive = false;
    void captureSide(FadeSide& side, const FadeSide& other);
    void advanceCrossfade(float played);
    void applyCrossfade();

    /// Tout ce que le spectacle a changé : de quoi annuler un PANIC.
    struct LiveState {
        DagSnapshot dag;
        std::list<ZoneSnapshot> zones, restZones;
        std::vector<std::array<std::pair<bool, std::vector<int>>, 16>> triggers;
        std::vector<std::string> chords, chordOrder;
        std::vector<int> wheel;
        FadeSide sides[2];
        float crossfade = 0.0f;
        bool crossfadeActive = false, fadeAtRest = false;
    };
    LiveState liveState() const;
    void backToRest();
    void restore(const LiveState& before);
    void chordMenu(TriggerSlot& trig);
    std::vector<int> livePresets() const;
    // Auto-crossfade
    bool mAutoFading = false;
    float mAutoDone = 0.0f;         ///< battements joués depuis le début du fondu
    float mAutoDurationBeats = 4.0f;
    float mAutoStartPos = 0.0f;
    float mAutoTargetPos = 1.0f;
    bool mAutoBounce = false;

    void renderCrossfader();
    std::vector<std::pair<std::string, ImVec4>> mLayout;
    void note(const char* name, ImVec2 from, ImVec2 to) { mLayout.emplace_back(name, ImVec4(from.x, from.y, to.x, to.y)); }
    void noteItem(const char* name);
    ImVec2 mViewCorner{0.0f, 0.0f};


public:
    /// Emplacement de chaque élément dessiné à la dernière image : x0, y0, x1, y1 en pixels.
    const std::vector<std::pair<std::string, ImVec4>>& getLayout() const { return mLayout; }
    const std::array<float, 5>& getLevels() const { return mBands; }

public:

    /// Un contrôleur pousse un fader (0 à 1) ou appuie sur un pad de la page affichée.
    void moveFader(int index, float part);
    void holdTrigger(int slot, bool pressed);
    /// Fin d'image : un pad tenu à la souris qui n'est plus dessiné (page tournée, mode Performance quitté) est lâché.
    void letGo();

    /// Chord snapshot management (for ChordSystem → DagSnapshot connection)
    void captureChordSnapshot(const std::string& chordName);
    void applyChordSnapshot(const std::string& chordName);
    void removeChordSnapshot(const std::string& chordName);
    bool hasChordSnapshot(const std::string& chordName) const { return mChordSnapshots.count(chordName) > 0; }
    auto& getChordSnapshots() { return mChordSnapshots; }
    const auto& getChordSnapshots() const { return mChordSnapshots; }
    void setChordSnapshots(const std::map<std::string, DagSnapshot>& snaps) { mChordSnapshots = snaps; }

    /// Zone snapshot management (v3.4 Lot O — Scene Switcher)
    void captureChordZoneSnapshot(const std::string& chordName, const SurfaceMap& map, const Ogre::Camera* cam);
    void applyChordZoneSnapshot(const std::string& chordName);
    void removeChordZoneSnapshot(const std::string& chordName);
    /// Vrai si l'accord a une scène à rappeler ; sans zone, il reste la caméra.
    bool hasChordZoneSnapshot(const std::string& chordName) const { return mChordZoneSnapshots.count(chordName) > 0; }
    /// Exécute l'action d'un pad ou de la timeline. Rend le numéro du preset demandé, ou 0.
    int executeTriggerAction(const std::string& action);
    bool isChordActive(const std::string& name) const;
    /// Un nœud change de nom : faders, pads, clichés et fondu le suivent.
    void renameNode(const std::string& from, const std::string& to);
    /// L'accord change de nom sur la timeline : ses clichés et les pads qui l'appellent suivent.
    void renameChord(const std::string& from, const std::string& to);
    /// Une section change de nom : les pads et les macros qui y mènent suivent.
    void renameSection(const std::string& from, const std::string& to);
    /// Un look de lumière change de nom : les pads qui le rappellent suivent.
    void renameLook(const std::string& from, const std::string& to);
    void setEngine(StudioEngine* engine) { mCurrentEngine = engine; }
    auto& getChordZoneSnapshots() { return mChordZoneSnapshots; }
    const auto& getChordZoneSnapshots() const { return mChordZoneSnapshots; }
    void setChordZoneSnapshots(const std::map<std::string, ZoneSnapshot>& snaps) { mChordZoneSnapshots = snaps; }

    /// Returns the name of the active chord that has a zone snapshot, or empty string if none.
    std::string getActiveSceneChord() const {
        if (mTriggerPages.empty()) return {};
        for (auto& page : mTriggerPages) {
            for (auto& slot : page) {
                if (!slot.active) continue;
                if (slot.action.rfind("chord:", 0) == 0) {
                    std::string chordName = slot.action.substr(6);
                    if (mChordZoneSnapshots.count(chordName) > 0) return chordName;
                }
            }
        }
        return {};
    }

    // Accessors for save/load
    auto& getTriggerPages() { return mTriggerPages; }
    const auto& getTriggerPages() const { return mTriggerPages; }
    int getCurrentTriggerPage() const { return mCurrentTriggerPage; }
    void nextTriggerPage() { if (!mTriggerPages.empty()) mCurrentTriggerPage = (mCurrentTriggerPage + 1) % static_cast<int>(mTriggerPages.size()); }
    /// Commence, ou abandonne, l'apprentissage MIDI du fader survolé.
    void learnHoveredFader() { if (mHoveredFader >= 0) toggleFaderLearn(mHoveredFader); }
    /// Au clavier : passe au fader voisin, ou pousse le fader choisi d'une part de sa course.
    void chooseFader(int step) { mChosenFader = (mChosenFader + step + 8) % 8; }
    void nudgeFader(float part);
    /// La course et la valeur d'une entrée, telles qu'un fader les prend, et le fader qui la prend.
    static FaderInput faderInput(AnimationNode& node, const std::string& port, float value);
    static void assign(FaderSlot& fader, const std::string& node, const FaderInput& input);
    auto& getFaders() { return mFaders; }
    const auto& getFaders() const { return mFaders; }
    auto& getWheelPresets() { return mWheelPresets; }
    const auto& getWheelPresets() const { return mWheelPresets; }

    // Test automation accessors (v3.2.5)
    void setCrossfadePos(float pos) { mCrossfadePos = pos; mCrossfadeActive = true; }
    void startAutoCrossfade(float beats) {
        mAutoFading = true; mAutoDurationBeats = beats;
        mAutoDone = 0.0f; mAutoStartPos = mCrossfadePos;
        mAutoTargetPos = (mCrossfadePos < 0.5f) ? 1.0f : 0.0f;
        mCrossfadeActive = true;
    }
    float getCrossfadePos() const { return mCrossfadePos; }
    bool isCrossfaderOn() const { return mCrossfadeActive; }
    /// Pose le fondu A/B tel quel (relecture d'une prise).
    void setCrossfader(bool on, float pos) {
        if (on != mCrossfadeActive) mAppliedPos = -1.0f;
        mCrossfadeActive = on;
        mCrossfadePos = pos;
        mAutoFading = false;
    }
    bool isCrossfading() const { return mAutoFading; }
    /// Les deux côtés du fondu et sa position, gardés dans le projet. Nul tant qu'il n'y a rien.
    nlohmann::json crossfaderToJson() const;
    void crossfaderFromJson(const nlohmann::json& saved);
    /// Clic sur la roue : charge ce preset, sur l'objet choisi s'il lui en faut un.
    void fireWheel(int index);
    /// Noms d'accord connus : ceux des pads, de la timeline et des clichés.
    std::vector<std::string> knownChords() const;
    /// Accord que désigne un nom écrit à la main : « Refrain » est l'accord « Chorus », sauf si un accord s'appelle vraiment « Refrain ».
    std::string chordCalled(const std::string& typed) const;
    std::function<std::vector<std::string>()> onListChords;     ///< accords de la timeline
    /// Mémorise l'état de la scène sur le côté A ou B du fondu.
    void captureCrossfade(bool sideB);
    /// Charge un preset d'un seul côté du fondu. Un côté encore vide prend la scène actuelle.
    void loadPresetOnSide(bool sideB, const std::string& preset);
    /// Clic sur un déclencheur : l'allume, ou l'éteint s'il l'est déjà.
    void clickTrigger(int page, int slot);
    /// Un pad de scène ou de section se lance à chaque appui : il n'a rien à éteindre.
    static bool launches(const TriggerSlot& trig);
    /// Ce que montre un pad qui rend compte d'un état (accord, scène, section, lumière) ; rien pour les autres.
    std::optional<bool> shownState(const TriggerSlot& trig) const;
    /// Donne une autre action à un pad, qui rend d'abord ce qu'il tenait ; une scène ou une lumière reste comme elle est.
    void give(TriggerSlot& trig, const std::string& action, const std::string& label);
    void setCurrentTriggerPage(int page) {
        if (page >= 0 && page < static_cast<int>(mTriggerPages.size())) mCurrentTriggerPage = page;
    }
    bool isMacroRunning() const { return mMacroRunner.running; }
    void setSceneGrid(int beats) { mSceneGrid = beats; }
private:
    int mSceneGrid = 4;
public:
};

} // namespace bbfx
