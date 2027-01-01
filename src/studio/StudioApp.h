#pragma once

#include "ScoreRunner.h"
#include "StudioEngine.h"
#include "panels/ViewportPanel.h"
#include "panels/NodeEditorPanel.h"
#include "panels/InspectorPanel.h"
#include "panels/TimelinePanel.h"
#include "panels/PresetBrowserPanel.h"
#include "panels/PerformanceModePanel.h"
#include "panels/ConsolePanel.h"
#include "panels/SetEditorPanel.h"
#include "panels/SceneHierarchyPanel.h"
#include "panels/CompositorStackPanel.h"
#include "panels/ShaderGalleryPanel.h"
#include "panels/MaterialEditorPanel.h"
#include "panels/UndoHistoryPanel.h"
#include "panels/MidiActivityPanel.h"
#include "panels/MusicPanel.h"
#include "panels/LookPanel.h"
#include "panels/MeterPanel.h"
#include "gallery/ShowRoom.h"
#include "panels/MidiMappingPanel.h"
#include "panels/OutputManagerPanel.h"
#include "panels/OscBrowserPanel.h"
#include "panels/SurfaceEditorPanel.h"
#include "panels/LightsPanel.h"
#include "panels/NetworkPanel.h"
#include "panels/MasterViewPanel.h"
#include "panels/AssetBrowserPanel.h"
#include "panels/CommandPalette.h"
#include "panels/DocumentationPanel.h"
#include "panels/AssistantPanel.h"
#include "panels/AssistantSetUp.h"
#include "ShaderPreviewRenderer.h"
#include "WarpWizard.h"
#include "SurfaceMap.h"
#include "CommandPort.h"
#include "SharedShow.h"
#include "Takes.h"
#include "CameraConsent.h"
#include "panels/TakesMenu.h"
#include "../midi/MidiDeviceManager.h"
#include "Debugger.h"
#include "commands/CommandManager.h"
#include <imgui_te_engine.h>
#include "NodeTypeRegistry.h"
#include "SettingsManager.h"
#include "project/ProjectSerializer.h"
#include "project/ExportDialog.h"
#include "project/ShowExporter.h"
#include "TextureThumbnailCache.h"
#include "../core/AssetManifest.h"
#include "../core/AutomationEngine.h"
#include "../core/PortRef.h"
#include "../core/LuaAnimationNode.h"

#include <sol/sol.hpp>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <chrono>
#include <functional>

namespace bbfx::assistant {
class Channel;
class Tools;
}

namespace bbfx {

/// Top-level application class for BBFx Studio.
///
/// Owns the full render loop: SDL3 events → ImGui frame → OGRE RenderTexture → swap.
/// Orchestrates all panels (Viewport, Node Editor, Inspector, Timeline, Presets, Performance).
class EffectRackPanel;

/// Le message d'une erreur Lua, sans la pile d'appels.
std::string luaErrorText(const sol::protected_function_result& result);

class StudioApp {
public:
    explicit StudioApp(sol::state& lua, const std::string& initialScript = "",
                       bool forceDefault = false, bool forceReset = false,
                       const std::string& initialDemo = "", const std::string& initialProject = "");
    ~StudioApp();

    /// Run the main loop until the user closes the window.
    void run();

    StudioEngine* getEngine() { return mEngine.get(); }
    /// Applique tout de suite les réglages qui viennent d'être enregistrés.
    void applySettings();
    void applyLanguage();
    /// Ferme le Studio à la fin de l'image, avec ce code de sortie.
    void requestQuit(int exitCode = 0) { mRunning = false; mExitCode = exitCode; }
    /// Code rendu si le Studio s'arrête avant un `requestQuit` (essai interrompu).
    void setExitCode(int code) { mExitCode = code; }
    int exitCode() const { return mExitCode; }

    NodeEditorPanel* getNodeEditorPanel() { return mNodeEditorPanel.get(); }
    InspectorPanel* getInspectorPanel() { return mInspectorPanel.get(); }
    TimelinePanel* getTimelinePanel() { return mTimelinePanel.get(); }
    PresetBrowserPanel* getPresetBrowserPanel() { return mPresetBrowserPanel.get(); }
    MaterialEditorPanel* getMaterialEditorPanel() { return mMaterialEditorPanel.get(); }
    ConsolePanel* getConsolePanel() { return mConsolePanel.get(); }
    SurfaceEditorPanel* getSurfaceEditorPanel() { return mSurfaceEditorPanel.get(); }
    SetEditorPanel* getSetEditorPanel() { return mSetEditorPanel.get(); }
    CompositorStackPanel* getCompositorStackPanel() { return mCompositorStackPanel.get(); }
    /// v3.5.2 Sprint S7 Lot Y — exposes the LearnPanel for tests + scripting.
    class LearnPanel* getLearnPanel() { return mLearnPanel.get(); }
    ViewportPanel* getViewportPanel() { return mViewportPanel.get(); }
    /// Premier objet 3D de la sélection, ou vide.
    std::string chosenObject() const;
    EffectRackPanel* getEffectRackPanel() { return mEffectRackPanel.get(); }
    MidiActivityPanel* getMidiActivityPanel() { return mMidiActivityPanel.get(); }
    MusicPanel& getMusicPanel() { return mMusicPanel; }
    void showMidiActivity(bool on) { mShowMidiActivity = on; }
    /// Crée le nœud d'un contenu choisi (modèle, texture, matière, shader, particules, effet) et le relie
    /// à l'objet visé, à l'image suivante ; une seule annulation. `then` reçoit le nom du nœud créé.
    void addContent(const std::string& type, const std::string& value, const std::string& object = "",
                    std::function<void(const std::string&)> then = {});
    /// Le même geste, tout de suite ; à appeler entre deux images. Rend le nom du nœud, ou rien.
    std::string addContentNow(const std::string& type, const std::string& value, const std::string& object = "");
    /// Ouvre ou ferme un panneau par son nom du menu (tests). Faux si ce nom est inconnu.
    bool showPanel(const std::string& name, bool on);
    /// Le titre de la fenêtre d'un panneau, qui en est l'identité.
    static std::string windowOf(const std::string& panel);
    /// Ouvre ce panneau et le met devant, même caché derrière un onglet. Faux si aucun n'a ce nom.
    bool bringForward(const std::string& name);
    /// Chaque panneau et ce qui l'ouvre, sous son nom anglais.
    std::map<std::string, bool*> panelSwitches();
    /// Tout ce que la palette de commandes propose, hors plugins.
    void listCommands(std::vector<CommandPalette::Command>& list);
    PerformanceModePanel* getPerformanceModePanel() { return mPerformanceModePanel.get(); }
    /// Enregistre le projet sous ce nom. Rend false, après l'avoir affiché, en cas d'échec.
    bool saveProject(const std::string& path);
    /// Remplace la scène par ce projet. Un fichier inutilisable laisse la scène en place.
    bool loadProject(const std::string& path);
    /// Ouvre un modèle de projet (`lua/templates/<name>.lua`) ou une démo
    /// (`lua/demos/projects/<name>_builder.lua`) à la place de la scène, au début de
    /// l'image suivante. Tempo du contenu compris.
    void openTemplate(const std::string& name);
    void openDemo(const std::string& name);
    /// Ouvre un show de lua/shows/ ; `play` : le lance aussitôt.
    void openShow(const std::string& name, bool play = false);
    /// Ouvre tout de suite le script d'un modèle ou d'une démo ; rend false s'il est illisible.
    /// À appeler entre deux images.
    bool openSceneScript(const std::string& path, const std::string& title);
    /// Ouvre un contenu déjà lu : un projet entier écrit en Lua, ou un modèle avec sa fonction `setup`.
    bool openSceneTable(const sol::table& scene, const std::string& path, const std::string& title);
    /// Dit à l'écran et au journal pourquoi un contenu ne s'ouvre pas.
    void reportUnopened(const std::string& title, const std::string& why);
    /// Scène vide, sans nom.
    void newProject();

    // Gestes de l'utilisateur qui remplacent la scène ou ferment le Studio : ils demandent
    // d'abord quoi faire d'un projet modifié (OBJ-353-351).
    void requestNew()                            { leaveProject([this] { newProject(); }); }
    void requestOpen(const std::string& path)    { leaveProject([this, path] { loadProject(path); }); }
    void requestTemplate(const std::string& name) { leaveProject([this, name] { openTemplate(name); }); }
    void requestDemo(const std::string& name)    { leaveProject([this, name] { openDemo(name); }); }
    void requestExit();
    /// Fait `next` une fois réglé le sort d'un projet modifié.
    void leaveProject(std::function<void()> next);
    /// Ctrl+S : demande un nom si le projet n'en a pas. Rend false s'il n'est pas enregistré.
    bool saveCurrent();
    bool saveAs();
    /// Échap : ferme la fenêtre surgissante, quitte le mode en cours ou désélectionne.
    void escape();
    /// Un nœud vient d'être choisi dans le panneau `from` : les autres le montrent aussi.
    void showSelection(const std::string& nodeName, const void* from);

    /// Le projet a changé depuis son ouverture ou son dernier enregistrement.
    bool isModified();
    /// Ce qui distingue le projet de sa dernière sauvegarde, pour les essais : « commands », « content », « stage ».
    std::string modifiedBy();
    std::pair<std::string, std::string> documentText();
    const std::string& getProjectPath() const { return mProjectPath; }
    /// Éléments que la dernière ouverture n'a pas pu rétablir.
    const std::vector<std::string>& loadProblems() const { return mSerializer.problems(); }

    enum class LeaveAnswer { None, Save, Discard, Cancel };
    /// La question « enregistrer les modifications ? » est posée.
    bool isAskingToLeave() const { return mAfterLeave || mLeavesExport; }
    void answerLeave(LeaveAnswer answer) { mLeaveAnswer = answer; }
    /// Récupération proposée après un arrêt brutal.
    const std::string& recoverableFile() const { return mRecovery.autosave; }
    void recover();
    /// Réponse toute prête à la prochaine demande de fichier (tests).
    void setNextFileChoice(std::string path) { mFileChoices.push_back(std::move(path)); }
    int fileDialogCount() const { return mFileDialogCount; }
    /// Nœuds dont le code Lua, jamais accepté sur ce PC, attend un accord.
    std::vector<class LuaAnimationNode*> heldCode();
    bool isAskingAboutCode() const { return mAskingCode || mShowCodeDialog; }
    CameraConsent& getCameraConsent() { return mCameraConsent; }
    /// L'utilisateur accepte le code de ce projet, sur ce PC, une fois pour toutes.
    void allowCode();
    void autoSaveNow();
    /// L'heure de la sauvegarde automatique est venue (tests).
    void hurryAutoSave() { mLastAutoSave = {}; }
    /// Le travail proposé ne sert plus ; s'il y en a un autre, il est proposé à son tour.
    void ignoreRecovery();
    /// Le morceau du projet a changé de place : demande où il est.
    void findTrack();
    /// Un second Studio ouvert sur ce PC : la séance n'est pas la sienne (tests).
    void ownSession(bool own);
    bool isRunning() const { return mRunning; }
    /// Revient sur une fermeture qui n'a pas encore eu lieu (tests).
    void keepRunning() { mRunning = true; }
    /// Ce qu'un enregistrement écrirait, hors graphe.
    nlohmann::json documentState() { return ProjectSerializer::stateToJson(captureState()); }
    bool isPerformanceMode() const { return mPerformanceMode; }
    void showPerformanceMode(bool on) { setPerformanceMode(on); }
    WarpWizard&  getWarpWizard()  { return mWarpWizard; }
    SurfaceMap*  getSurfaceMap()  { return mSurfaceMap.get(); }
    TextureThumbnailCache& getThumbCache() { return *mThumbCache; }
    SharedShow& getSharedShow() { return *mSharedShow; }
    CommandPort& getCommandPort() { return mCommandPort; }
    Takes& getTakes() { return *mTakes; }
    /// Rejoue une prise enregistrée avec REC, ou en fait des pistes modifiables.
    void playTake(const std::string& file);
    void takeToTracks(const std::string& file);
    void applyCommandPort();
    NetworkPanel& getNetworkPanel() { return *mNetworkPanel; }
    LightsPanel& getLightsPanel() { return mLightsPanel; }
    bool& showMasterView() { return mShowMasterView; }
    /// v3.5.2 Sprint S7 Lot Z — exposes AssetBrowser for ABH-001 assertion.
    AssetBrowserPanel* getAssetBrowserPanel() { return mAssetBrowserPanel.get(); }

    /// PANIC : la scène revient à son état de repos. Avec `all`, les sorties aussi : warps et
    /// fondus de projecteurs à plat, partage de texture et DMX coupés. Un seul Ctrl+Z annule tout.
    void panic(bool all);

    // ── Pour les panneaux et les commandes ──
    /// Prend ce fichier comme morceau du projet (annulable). La partition reste : elle est en mesures.
    void loadTrack(const std::string& path);
    /// Ajoute au projet une scène enregistrée dans un fichier.
    void addScene(const std::string& path);
    /// Nom de fichier tiré d'un nom libre : ce qu'un disque refuse devient un tiret.
    static std::string asFileName(std::string name);
    /// Ajoute une vidéo, convertie d'abord en arrière-plan s'il le faut, sur l'objet choisi s'il y en a un.
    void addVideo(const std::string& path);
    /// Export demandé en ligne de commande : fait dès que le projet est prêt, puis le Studio se ferme.
    struct RenderRequest {
        std::string target;
        int width = 1920, height = 1080, fps = 60;
        std::string section;
        int firstBar = 0, lastBar = 0;      ///< comptées à partir de 1 ; 0 : tout le show
        double seconds = 0.0;               ///< durée depuis le début, à la place de tout le show
        bool loop = false;
    };
    void renderAndQuit(RenderRequest request) { mRenderRequest = std::move(request); }
    /// Le script d'un show ou d'une démo livrés, retrouvé par son nom ; vide si aucun ne le porte.
    static std::string deliveredScript(const std::string& name);
    /// Le contenu donné au lancement se joue dès l'ouverture, en mode Performance.
    void playAtStart() { mPlayAtStart = true; }
    ShowExporter& getExporter() { return mExporter; }
    ExportDialog& getExportDialog() { return mExportDialog; }
    ShowRoom& getShowRoom() { return mShowRoom; }
    DocumentationPanel& getDocumentationPanel() { return mDocumentationPanel; }
    assistant::Channel& getChannel() { return *mChannel; }
    assistant::Tools& getTools() { return *mTools; }
    assistant::Assistant& getAssistant() { return *mAssistant; }
    AssistantPanel& getAssistantPanel() { return *mAssistantPanel; }
    AssistantSetUp& getAssistantSetUp() { return *mAssistantSetUp; }
    /// Ouvre ou ferme l'assistant ; en mode Performance, à côté de l'image.
    void showAssistant(bool on);
    bool isAssistantShown() const { return mPerformanceMode ? mShowAssistantLive : mShowAssistant; }
    /// Le dernier panneau où l'utilisateur a cliqué ou écrit, l'assistant mis à part.
    const std::string& getActivePanel() const { return mActivePanel; }
    void applyChannel();
    /// Ouvre ou ferme la boucle locale, selon les réglages.
    /// La galerie accueille l'utilisateur, si le réglage le veut et si rien d'autre n'est demandé au lancement.
    void showcaseAtStart() { mShowcaseAtStart = true; }
    /// Suit un lien bbfx:// donné au lancement ; la galerie reste fermée, elle couvrirait ce qu'il montre.
    void followAtStart(const std::string& link);
    void setFullScreen(bool on);
    bool isFullScreen() const { return mFullScreen; }
    /// Fait ceci entre deux images, là où créer et supprimer des nœuds est permis.
    void later(std::function<void()> what) { mBetweenFrames.push_back(std::move(what)); }

private:
    friend class ShowRoom;      // l'accueil conduit l'ouverture, la lecture et le mode Performance

    // ── Init ─────────────────────────────────────────────────────────────────
    void initImGui();
    void shutdownImGui();
    void applyDarkTheme();

    // ── Per-frame ─────────────────────────────────────────────────────────────
    void handleEvents();
public:
    /// Un coin montré à la mire de calibrage ; le quatrième pose la déformation, annulable.
    void calibrate(float x, float y);
private:
    void handleEvent(const SDL_Event& evt);

    // Raccourcis clavier : tous passent par handleShortcut, quel que soit le panneau qui a le
    // clavier. Elle rend true si la touche a servi.
    bool handleShortcut(const SDL_KeyboardEvent& key);
    bool panelShortcut(SDL_Keycode key);               // Ctrl+Maj+lettre
    bool performanceShortcut(const SDL_KeyboardEvent& key);
    void keyReleased(const SDL_KeyboardEvent& key);
    bool editShortcut(const SDL_KeyboardEvent& key, bool ctrl);
    void renderFrame();
    void followRename(const std::string& from, const std::string& to);
    void forgetNode(AnimationNode& node); ///< avant destruction : l'interface oublie le nœud
    void renderMenuBar();
    std::string templateTitle(const std::string& name) const;
    /// Panneau que l'on montre ou cache.
    struct PanelSwitch { const char* name; const char* key; bool StudioApp::* shown; };
    /// Panneaux du menu View, puis ceux des autres menus.
    static const std::vector<PanelSwitch>& viewPanels();
    static const std::vector<PanelSwitch>& toolPanels();
    void renderPanels();
    /// Quels que soient les panneaux dessinés : Échap ferme la fenêtre en cours, un bouton tenu qui a disparu est lâché.
    void finishPanels(bool covered);
    /// Début d'image : messages MIDI et manette vers les réglages qu'ils commandent.
    void updateControllers();
    void renderAboutDialog();
    void renderShortcutsDialog();
    void renderRecoveryDialog();
    void askAboutCode();
    void renderCodeDialog();
    void renderDeepLinkConfirmDialog();
    /// `bbfx://run/<plugin>/<nœud>`, une fois accepté : démarre le plugin et ajoute ce nœud à la scène.
    void runFromLink(const std::string& id, const std::string& type);   // confirmation avant enable/run via deep-link externe
    void renderSettingsDialog();
    /// Destroys every user node (DAG vertices + their OGRE entities/lights/particles),
    /// keeping only the root "time" node and runtime-only nodes (shell/, _dbg_, _test_).
    /// Used by File → New and File → Open (so loading a project replaces the scene
    /// instead of merging the new nodes into the current one).
    void initPluginApi();
    void clearUserGraph();
    /// Seul point de remise à zéro : graphe, accords, pistes, déclencheurs, faders, clichés,
    /// pile d'effets, associations, zones, sélection, annulation, tempo et position.
    void resetScene();
    /// Lit, valide, puis remplace la scène. Ne change ni le nom ni les projets récents.
    bool openDocument(const std::string& path);
    /// Pose un projet lu à la place de celui qui est ouvert. `path` : d'où il vient, pour retrouver ses fichiers.
    /// `file` : le fichier du projet ; vide pour un contenu écrit en Lua, qui n'en est pas un.
    void placeDocument(ProjectSerializer::Document& document, const std::string& path, const std::string& file);
    ProjectSerializer::ProjectState captureState();
    void applyState(const ProjectSerializer::ProjectState& state);
    void renderLeaveDialog();
    void tellInstallWaits();
    void renderExportLeaveDialog();
    /// Un fichier déposé sur la fenêtre.
    void openDropped(const std::string& path);
    void tellTrack();
    void renderLoadReport();
    void setPerformanceMode(bool on);
    std::string chooseFile(bool save);
    std::string pickFile(const char* filter, const char* title);
    std::string pickSaveFile(const char* filter, const char* title, const char* name);
    /// Enregistre une scène dans un fichier choisi par l'utilisateur.
    void saveScene(const std::string& scene);
    std::string chooseSetFile(bool save);
    /// Ouvre le projet d'un segment du Set Editor, puis pose son tempo.
    void openSegment(const SetEditorPanel::Segment& segment);
    void rememberProject(const std::string& path);
    void updateTitle();
    /// Remplace la scène par celle que construit un script livré ({ bpm, setup }).
    /// Un détecteur de tempo présent dans la scène donne le sien à chaque nouvelle mesure.
    void followDetectedTempo();
    /// Avance la lecture d'une image : horloge et morceau, scènes, partition, accords et automation.
    void playFrame(class RootTimeNode& time);
    /// Cherche un fichier cité par un projet : à sa place, sinon à côté du projet.
    static std::string findBeside(const std::string& file, const std::string& project);
    /// Action posée sur la timeline : `chord:`, `chord_jump:`, `preset:`, `enable:`, `disable:`…
    /// `late` : battements écoulés depuis sa position exacte.
    void runTimelineAction(const std::string& action, float late);
    PortFade mChordFade;
    ScoreRunner mScoreRunner;
    unsigned mSeeks = 0;            // sauts de l'horloge déjà suivis par la partition
    bool mPlaying = false;

    // État de repos de PANIC : il suit les modifications faites hors spectacle.
    void followRestState();
    CommandManager::Revision mRestRevision;
    bool mKeepRest = false;
    float mDetectedTempo = 0.0f;
    /// Gestes demandés pendant le dessin de l'interface, exécutés entre deux images.
    std::vector<std::function<void()>> mBetweenFrames;

    // ── Node type registration ──────────────────────────────────────────────
    void initNodeTypeRegistry();

    // ── Project / IO ─────────────────────────────────────────────────────────
    void tickAutoSave();

    // ── State ────────────────────────────────────────────────────────────────
    sol::state& mLua;
    std::unique_ptr<StudioEngine> mEngine;
    bool mRunning = true;
    int mExitCode = 0;
    bool mPerformanceMode = false;
    bool mForceDefault = false;
    bool mForceReset = false;
    std::string mInitialScript;
    std::string mInitialDemo;   // nom d'un show ou d'une démo donné au lancement
    bool mPlayAtStart = false;
    bool mShowcaseAtStart = false, mLinkAtStart = false;
    void openGalleryAtStart();
    /// Au premier démarrage, fait assembler les programmes graphiques derrière un message (FirstStart).
    void prepareGraphics();
    bool drawPreparation(int done, int all);
    bool mFullScreen = false;
    std::string mInitialProject;   // projet donné au lancement, à la place du dernier ouvert
    std::string mLayoutFile;       // disposition des panneaux (ImGui en garde l'adresse)

    // Project state
    /// Une ligne reçue par le port de commande ; `limited` : d'un autre PC sans accès complet.
    std::string runCommand(const std::string& text, bool limited);
    void applyMusicOutput();
    std::string mProjectPath;     // vide : projet jamais enregistré
    std::string mTimeSignature = "4/4";   // conservée telle quelle, sans réglage dans l'interface
    bool mSceneReady = false;     // la scène de démarrage est en place
    bool mRecovered = false;      // travail récupéré, pas encore enregistré
    std::string mSceneTitle;      // titre d'une scène sans fichier (« demo: … »)
    std::string mWindowTitle;
    std::vector<std::string> mRecentProjects;
    std::map<std::string, AssetManifest::Entry> mDeliveredAssets;   // revenus à chaque démarrage

    /// Empreinte de ce que l'utilisateur a fait du projet. `stage` : sorties et zones, que les
    /// changements de scène du mode Performance font bouger sans modifier le projet.
    struct DocumentMark {
        CommandManager::Revision commands;
        std::size_t content = 0, stage = 0;
        bool operator==(const DocumentMark&) const = default;
    };
    DocumentMark documentMark();
    void markSaved();
    std::optional<DocumentMark> mSavedMark, mAutosavedMark;
    std::size_t mStageHash = 0;
    int mSettling = 0;            // images avant de considérer une ouverture comme terminée
    bool mOpening = true;         // jusqu'à ce que tous les décors du projet soient prêts : tout se lit sur place
    bool mModified = false;       // dernier état connu, pour l'affichage
    bool mInputSeen = false;      // clavier ou souris depuis le dernier contrôle
    std::chrono::steady_clock::time_point mLastModifiedCheck;
    void followProjectState();

    std::function<void()> mAfterLeave;
    bool mLeavesExport = false;         // on ferme pendant un export : la question est posée
    unsigned mOpenings = 0;             // scènes ouvertes depuis le lancement
    CommandManager::Revision mCopiedRevision{};     // dernier geste gardé par la copie de secours
    LeaveAnswer mLeaveAnswer = LeaveAnswer::None;
    std::vector<std::string> mFileChoices;
    int mFileDialogCount = 0;
    unsigned mEscapedPopup = 0;   // fenêtre qu'Échap doit fermer à la fin de l'image
    bool mInstallWaits = false;   // une question d'installation attend la fin du spectacle
    bool mShowLoadReport = false;
    ProjectSerializer mSerializer;
    ShowExporter mExporter;
    ExportDialog mExportDialog{mExporter};
    std::optional<RenderRequest> mRenderRequest;
    int mRenderWait = 0;        // images attendues avant l'export demandé ; négatif une fois lancé
    void tickRender();

    // Auto-save
    std::chrono::steady_clock::time_point mLastAutoSave;
    std::string mAutosavePath;    // sauvegarde automatique de cette séance, s'il y en a une
    void discardAutosave();

    // ── Panels ───────────────────────────────────────────────────────────────
    std::unique_ptr<ViewportPanel>         mViewportPanel;
    std::unique_ptr<NodeEditorPanel>       mNodeEditorPanel;
    std::unique_ptr<InspectorPanel>        mInspectorPanel;
    std::unique_ptr<TimelinePanel>         mTimelinePanel;
    std::unique_ptr<PresetBrowserPanel>    mPresetBrowserPanel;
    std::unique_ptr<PerformanceModePanel>  mPerformanceModePanel;
    std::unique_ptr<ConsolePanel>          mConsolePanel;
    std::unique_ptr<SetEditorPanel>        mSetEditorPanel;
    std::unique_ptr<SceneHierarchyPanel>  mSceneHierarchyPanel;
    std::unique_ptr<AutomationEngine>     mAutomationEngine;
    double mShownBeat = 0.0;              // battement dont l'image montre les pistes
    float mPlayedBeats = 0.0f;            // battements joués par l'image en cours, zéro en pause
    std::unique_ptr<TextureThumbnailCache> mThumbCache;
    std::unique_ptr<CompositorStackPanel>  mCompositorStackPanel;
    std::unique_ptr<ShaderGalleryPanel>    mShaderGalleryPanel;
    std::unique_ptr<MaterialEditorPanel>   mMaterialEditorPanel;
    std::unique_ptr<ShaderPreviewRenderer> mPreviewRenderer;
    std::unique_ptr<MidiDeviceManager> mMidiDeviceManager;
    std::unique_ptr<UndoHistoryPanel>      mUndoHistoryPanel;
    std::unique_ptr<MidiActivityPanel>     mMidiActivityPanel;
    MusicPanel mMusicPanel;
    ShowRoom mShowRoom{*this, mLua};
    LookPanel mLookPanel;
    DocumentationPanel mDocumentationPanel;
    std::unique_ptr<assistant::Channel> mChannel;         // boucle locale : fermée tant que rien ne la demande
    std::unique_ptr<assistant::Tools> mTools;
    std::unique_ptr<assistant::Assistant> mAssistant;
    std::unique_ptr<AssistantPanel> mAssistantPanel;
    std::unique_ptr<AssistantSetUp> mAssistantSetUp;
    bool mShowAssistant = false, mShowAssistantLive = false;
    bool mSettingsAtAssistant = false;                      // la fenêtre Settings s'ouvre sur ses réglages
    std::string mActivePanel;
    void followActivePanel();
    MeterPanel mMeterPanel;
    bool mShowMusic = false;
    std::string mTrackAsked;        // morceau choisi à la main, dont l'arrivée n'est pas encore dite
    bool mShowLook = false;
    bool mShowMeter = false;
    bool mShowDocumentation = false;
    std::unique_ptr<MidiMappingPanel>      mMidiMappingPanel;
    std::unique_ptr<EffectRackPanel> mEffectRackPanel;
    std::unique_ptr<OutputManagerPanel>    mOutputManagerPanel;
    std::unique_ptr<OscBrowserPanel>       mOscBrowserPanel;
    std::unique_ptr<SurfaceEditorPanel>    mSurfaceEditorPanel;
    std::unique_ptr<NetworkPanel>          mNetworkPanel;
    LightsPanel mLightsPanel;
    std::unique_ptr<MasterViewPanel>      mMasterViewPanel;
    std::unique_ptr<AssetBrowserPanel>    mAssetBrowserPanel;  // v3.5.1 Lot L
    std::unique_ptr<class LearnPanel>     mLearnPanel;         // v3.5.2 Sprint S7 Lot Y (instancie le LearnPanel ecrit en Sprint S4)

    // ── Surface Map (v3.4 Lot E) ───────────────────────────────────────────────
    std::unique_ptr<SurfaceMap>            mSurfaceMap;

    CommandPort                            mCommandPort;
    std::unique_ptr<Takes>                 mTakes;
    std::unique_ptr<TakesMenu>             mTakesMenu;
    std::shared_ptr<const Take> readTake(const std::string& file);
    std::unique_ptr<SharedShow>            mSharedShow;

    // ── Warp Calibration Wizard (v3.4 Lot D) ─────────────────────────────────
    WarpWizard mWarpWizard;

    // ── Panel visibility toggles ──────────────────────────────────────────────
    bool mShowViewport      = true;
    bool mShowNodeEditor    = true;
    bool mShowInspector     = true;
    bool mShowTimeline      = true;
    bool mShowPresetBrowser = true;
    bool mShowConsole       = false;
    bool mShowSetEditor     = false;
    bool mShowSceneHierarchy = false;
    bool mShowCompositorStack = false;
    bool mShowShaderGallery  = false;
    bool mShowMaterialEditor = false;
    bool mShowUndoHistory    = false;
    bool mShowMidiActivity   = false;
    bool mShowMidiMapping    = false;
    bool mShowEffectRack     = false;
    bool mRackWasShown       = false;    // à l'image d'avant : refermé, le Rack n'attend plus de touche
    bool mShowOutputManager  = false;
    bool mShowOscBrowser     = false;
    bool mShowSurfaceEditor  = false;
    bool mShowNetworkPanel   = false;
    bool mShowLights         = false;
    bool mShowLightsLive     = false;                           // le même, dans le mode Performance : il n'y couvre pas l'image d'office
    bool& lightsShown() { return mPerformanceMode ? mShowLightsLive : mShowLights; }
    bool mLightsWereShown    = false;
    bool mShowMasterView     = false;
    bool mShowAssetBrowser   = true;   // v3.5.1 Lot L — open by default
    bool mShowLearnPanel     = false;  // v3.5.2 Sprint S7 Lot Y — Ctrl+Shift+L toggle
    bool mShowPluginManager    = false;  // v3.5 Lot D (placeholder) / Lot G (full)
    bool mShowPluginErrors     = false;  // v3.5 Lot G
    bool mShowCommunityBrowser = false;  // v3.5 Lot H
    bool mShowAuthorProfile    = false;  // v3.5 Lot I
    bool mShowGamepadPanel     = false;  // v3.5 Lot L
    std::unique_ptr<class PluginManagerPanel>    mPluginManagerPanel;
    std::unique_ptr<class PluginErrorsPanel>     mPluginErrorsPanel;
    std::unique_ptr<class CommunityBrowserPanel> mCommunityBrowserPanel;
    std::unique_ptr<class AuthorProfilePanel>    mAuthorProfilePanel;
    std::unique_ptr<class GamepadPanel>          mGamepadPanel;
    std::unique_ptr<class PluginAuthoringDialog> mPluginAuthoringDialog;
    bool mShowAbout         = false;
    bool mShowShortcuts     = false;
    bool mShowSettings      = false;
    bool mShowRecoveryDialog = false;
    bool mShowCodeDialog = false;
    bool mAskingCode = false;                    // sa fenêtre est à l'écran
    struct Recovery { std::string project, autosave; };
    Recovery mRecovery;           // travail d'une séance interrompue, celui de la question posée
    std::vector<Recovery> mWaiting;     // les autres, du plus récent au plus ancien ; sans réponse, ils restent à proposer
    CameraConsent mCameraConsent;

    // Deep-link (URL bbfx://) : enable/run d'un plugin tiers déclenché par une source
    // EXTERNE → confirmation utilisateur obligatoire avant d'exécuter du code plugin.
    bool mShowDeepLinkConfirm = false;
    std::string mDeepLinkAction;   // "enable" | "run"
    std::string mDeepLinkPluginId;
    std::string mDeepLinkNodeType; // pour "run"

    // ImGui Test Engine (v3.2.5)
    ImGuiTestEngine* mTestEngine = nullptr;
    void registerTests();
public:
    ImGuiTestEngine* getTestEngine() { return mTestEngine; }
private:
    bool mOwnsSession = false;         // le fichier de séance est le nôtre

    /// Autotest demandé par un test d'interface : exécuté entre deux images, sur le fil principal.
    enum class SelfTest { Idle, Requested, Done };
    SelfTest mSelfTest = SelfTest::Idle;
    int mSelfTestFailures = 0;
    /// Texte réellement dessiné dans la barre d'état, relevé seulement pour les tests.
    bool mCaptureStatusBar = false;
    std::string mStatusBarText;
    /// Fichier de séance : dit quel projet est ouvert et où est sa sauvegarde automatique, pour
    /// retrouver le travail après un arrêt brutal. Effacé à la fermeture.
    bool isModified(const DocumentMark& now);
    void openSession();
    void writeSession(bool closing = false);
    void nextRecovery();
    void closeSession();
};

} // namespace bbfx
