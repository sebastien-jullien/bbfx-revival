#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace bbfx {

/// Une taille et une cadence qu'une caméra sait donner. À zéro : au choix de BBFx.
struct CameraMode {
    int width = 0, height = 0;
    float rate = 0.0f;
    bool operator==(const CameraMode&) const = default;
};

struct CameraInfo {
    std::string name;
    std::vector<CameraMode> modes;
};

/// Une image de caméra : ses clartés, puis ses couleurs deux à deux, moitié moins larges et moins hautes (NV12).
struct CameraPicture {
    int width = 0, height = 0;
    std::vector<std::uint8_t> bytes;
    bool wide = false;              ///< couleurs de la haute définition (BT.709)
    bool full = false;              ///< clartés de 0 à 255, au lieu de 16 à 235
    double at = 0.0;                ///< heure d'arrivée, en secondes (Cameras::now)
    float mean = 0.0f;              ///< clarté moyenne, de 0 à 1
    /// Toute d'une seule clarté : SDL en donne de telles à la place d'une caméra qu'on vient de débrancher.
    bool blank = false;

    void resize(int w, int h);
    /// Relève sa clarté moyenne, et si elle est vide.
    void measure();
};

/// Une caméra en train de filmer. Tout s'y fait dans le fil de cette caméra.
class CameraDevice {
public:
    virtual ~CameraDevice() = default;
    /// La plus récente image arrivée depuis l'appel d'avant ; faux s'il n'y en a pas.
    virtual bool next(CameraPicture& into) = 0;
    virtual bool isLost() const = 0;
    virtual CameraMode mode() const = 0;
};

/// D'où viennent les caméras : le système par SDL, ou celle des essais.
class CameraDriver {
public:
    virtual ~CameraDriver() = default;
    /// Relève les caméras branchées, sans en allumer aucune. Peut prendre une seconde.
    virtual std::vector<CameraInfo> list() = 0;
    /// Allume une caméra. Lève avec la cause si elle ne s'ouvre pas.
    virtual std::unique_ptr<CameraDevice> open(const std::string& name, const CameraMode& mode) = 0;
    /// Repart de zéro pour voir ce qui vient d'être branché ; aucune caméra n'est ouverte à ce moment-là.
    virtual void renew() {}
    /// Change quand un appareil est branché ou débranché. Appelé par le fil de l'image.
    virtual unsigned changes() { return 0; }
};

/// Une caméra partagée par tous les nœuds qui la montrent. Son fil dort tant que personne n'en veut.
class CameraFeed {
public:
    enum class State {
        Off,            ///< personne ne la demande, ou elle n'a pas d'accord
        Opening,
        Live,
        Lost,           ///< débranchée, ou absente de ce PC
        Failed          ///< elle ne s'ouvre pas : getWhy() dit pourquoi
    };

    explicit CameraFeed(std::string name);
    ~CameraFeed();

    const std::string& getName() const { return mName; }
    State getState() const { return mState; }
    std::string getWhy() const;
    /// Ce qu'elle donne en ce moment.
    CameraMode getMode() const;
    /// La dernière image, gardée après un débranchement. Nulle avant la première.
    std::shared_ptr<const CameraPicture> latest() const;
    /// Images reçues depuis le lancement.
    unsigned getCount() const { return mCount; }

private:
    friend class Cameras;
    void want(bool on, const CameraMode& mode);
    void wake() { mWake.notify_all(); }
    void run(std::stop_token stop);
    void say(State state, std::string why = {});

    const std::string mName;
    std::atomic<State> mState{State::Off};
    std::atomic<unsigned> mCount{0};
    std::atomic<bool> mOpen{false};             ///< un appareil est tenu par ce fil

    mutable std::mutex mMutex;
    std::condition_variable_any mWake;
    bool mWanted = false;
    CameraMode mAsked, mMode;
    std::string mWhy;
    std::shared_ptr<const CameraPicture> mLatest;
    std::jthread mThread;
};

/// Les caméras de ce PC (OBJ-380-301 à 308). Aucune ne s'allume sans l'accord donné pour le projet ouvert.
///
/// Le relevé, l'ouverture et la lecture se font dans d'autres fils : l'image n'attend jamais une caméra. Rien de ce
/// qu'elles filment n'est écrit ni envoyé.
class Cameras {
public:
    static Cameras& instance();
    ~Cameras();

    /// L'heure des images, en secondes.
    static double now();

    /// Les caméras relevées. Le premier appel lance le relevé ; vide d'ici là.
    std::vector<CameraInfo> list();
    bool isListed() const { return mListed; }
    /// Change à chaque relevé.
    unsigned getListing() const { return mListing; }
    /// Le mode offert le plus proche de celui demandé. À zéro : 1280 x 720 à 30 images par seconde, ou ce qui s'en approche.
    static CameraMode nearest(const std::vector<CameraMode>& offered, const CameraMode& wanted);

    /// Un nœud veut cette caméra, à redire à chaque image ; sans nom, la première. Nul s'il n'y en a pas.
    std::shared_ptr<CameraFeed> want(const std::string& name, const CameraMode& mode);

    /// L'accord pour le projet ouvert. Le retirer coupe toutes les caméras.
    void allow(bool on);
    bool isAllowed() const { return mAllowed; }
    /// Vrai si une caméra filme, ou s'allume.
    bool isOn() const;
    /// Son nom, ou ceux de toutes, séparés par des virgules.
    std::string namesOn() const;

    /// Une fois par image : coupe ce que plus aucun nœud ne demande, et guette ce qui se branche.
    void update();
    /// Éteint tout et attend la fin des fils. À appeler tant que SDL existe.
    void shutdown();

    /// Essais : cette source remplace les caméras du PC ; nulle, elles reviennent.
    void pretend(std::shared_ptr<CameraDriver> driver);

private:
    friend class CameraFeed;
    Cameras();
    void look(std::stop_token stop);                    ///< le fil des relevés
    std::shared_ptr<CameraDriver> driver() const;
    bool isRenewing() const { return mRenewing; }

    mutable std::mutex mMutex;
    std::condition_variable_any mWake;
    std::shared_ptr<CameraDriver> mDriver, mRetired;    ///< celle d'avant vit tant qu'une de ses caméras se ferme
    std::vector<CameraInfo> mFound;
    std::vector<std::shared_ptr<CameraFeed>> mFeeds;
    /// Ce que les nœuds ont demandé à chacune : la taille, et quand.
    struct Wish { CameraMode mode; bool fresh = false; double at = -1.0; };
    std::vector<Wish> mWishes;                          ///< dans l'ordre de mFeeds
    bool mLooking = false;                              ///< un relevé est demandé ou en cours
    bool mFresh = false;                                ///< il repart de zéro
    std::atomic<bool> mListed{false}, mRenewing{false}, mAllowed{false};
    std::atomic<unsigned> mListing{0};
    std::optional<unsigned> mChanges;
    double mChangedAt = -1.0, mLookedAt = 0.0;
    std::jthread mLooker;
};

} // namespace bbfx
