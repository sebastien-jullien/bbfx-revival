#pragma once

#include <SDL3/SDL_opengl.h>

#include <array>
#include <chrono>
#include <string>
#include <unordered_map>
#include <vector>

namespace Ogre { class MovableObject; class Node; class SceneManager; }

namespace bbfx {

class AnimationNode;

/// Temps de calcul et temps graphique de chaque nœud, effet, étape de l'image et sortie (OBJ-360-401).
///
/// Une piste est une suite de moments : `mark` ferme le précédent et ouvre le suivant. Le temps
/// graphique vient de la carte elle-même, trois images plus tard, sans jamais l'attendre. Rien n'est
/// mesuré en détail tant que personne ne regarde ; le total de chaque image l'est toujours.
class Meter {
public:
    enum Track { Nodes, Objects, Effects, Steps, Outputs, Panels, kTracks };

    static Meter& instance();

    /// À qui appartient ce qui est dessiné sous ce nœud de décor.
    static void own(Ogre::Node& place, const AnimationNode& node);
    /// Mesure les objets de ce décor, un par un.
    static void watch(Ogre::SceneManager& scene);

    /// Quelqu'un regarde le détail. Chaque demande est rendue par `rest`.
    void look() { ++mViewers; }
    void rest() { --mViewers; }
    bool isDetailed() const { return mViewers > 0; }

    void beginFrame();
    void endFrame();

    /// Le moment qui commence est celui de `name`. Sans effet si le détail n'est pas demandé.
    void mark(Track track, const std::string& name) { if (isDetailed()) open(track, name); }
    void mark(const Ogre::MovableObject& object);
    /// Fin du dernier moment de la piste.
    void stop(Track track) { if (mOpen[track].line >= 0) close(track); }

    /// Quelques points de l'image en cours vers le tampon de lecture ouvert, sans les attendre. Le pilote fait alors partir ce que la
    /// carte a reçu : elle travaille, puis attend que le processeur finisse l'image. Cette attente n'est pas du travail : elle n'est pas comptée.
    void readBack(GLsizei width, GLsizei height, GLenum format, GLenum type);

    static constexpr int kKept = 240;           ///< images gardées
    struct Line {
        std::string name;
        Track track = Nodes;
        float cpu = 0.0f, gpu = 0.0f;           ///< moyennes récentes, en millisecondes par image
        float cpuTop = 0.0f, gpuTop = 0.0f;     ///< plus fortes valeurs gardées
        std::array<float, kKept> history{};     ///< processeur et carte ensemble, image par image
        float cost() const { return cpu + gpu; }

        double cpuNow = 0.0;                    // image en cours
        std::array<double, 4> gpuNow{};
        std::array<double, 4> cpuThen{};
        unsigned idle = 0;
    };
    /// Lignes vivantes, sans ordre. Le temps graphique d'un nœud compte ce qu'il dessine.
    const std::vector<Line>& getLines() const { return mLines; }
    /// La ligne la plus coûteuse d'une piste ; nulle si rien n'est mesuré.
    const Line* getHeaviest(Track track) const;

    /// Image entière, en millisecondes : calcul du programme (sans l'attente de l'écran), carte graphique.
    float getCpu() const { return mFrame.cpu; }
    float getGpu() const { return mFrame.gpu; }
    /// Durée d'une image à l'autre.
    float getInterval() const { return mInterval; }
    const std::array<float, kKept>& getCpuHistory() const { return mCpuHistory; }
    const std::array<float, kKept>& getGpuHistory() const { return mGpuHistory; }
    const std::array<float, kKept>& getIntervals() const { return mIntervals; }
    int getCursor() const { return mCursor; }
    /// Numéro de l'image, et de la dernière dont le temps graphique est connu.
    unsigned getFrame() const { return mCount; }

    /// Oublie tout, avant une mesure.
    void clear();
    /// À appeler tant que le contexte graphique existe.
    void release();

private:
    using Clock = std::chrono::steady_clock;
    static constexpr int kDelay = 4;            // images avant de relire la carte
    struct Moment { int line = -1; GLuint from = 0, to = 0; };
    struct Pending { std::vector<Moment> moments; std::vector<Moment> pauses; GLuint start = 0, end = 0; int used = 0; bool waiting = false; int cursor = 0; };
    struct Open { int line = -1; GLuint from = 0; Clock::time_point since; };

    void open(Track track, const std::string& name);
    void close(Track track);
    int lineOf(Track track, const std::string& name);
    GLuint stamp();                             // repère de temps posé dans la suite des ordres graphiques
    void collect(int slot);

    std::vector<Line> mLines;
    std::unordered_map<std::string, int> mPlaces[kTracks];
    Open mOpen[kTracks];
    std::vector<GLuint> mQueries[kDelay];
    Pending mPending[kDelay];
    Line mFrame;
    Clock::time_point mStart, mBefore;
    float mInterval = 0.0f;
    std::array<float, kKept> mCpuHistory{}, mGpuHistory{}, mIntervals{};
    int mViewers = 0, mCursor = 0, mSlot = 0;
    unsigned mCount = 0;
    bool mStarted = false;
};

} // namespace bbfx
