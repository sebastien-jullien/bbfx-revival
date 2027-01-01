#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace bbfx { class Stage; }

namespace bbfx::light {

using Universe = std::array<std::uint8_t, 512>;

/// Où un univers du projet part vraiment. Gardé sur le PC, pas dans le projet.
struct Route {
    int universe = 1;                                   ///< univers du projet, à partir de 1
    std::string protocol = "artnet";                    ///< "artnet" ou "sacn"
    std::string address;                                ///< boîtier ; vide : aucun envoi (Art-Net), envoi groupé (sACN)
    int remote = 1;                                     ///< univers du boîtier : Art-Net de 0 à 32767, sACN de 1 à 63999
    int priority = 100;                                 ///< sACN
    bool enabled = true;
    bool sync = false;                                  ///< les univers de ce boîtier se montrent ensemble (ArtSync, synchro sACN)
    std::string through;                                ///< envoi groupé : adresse de la carte réseau ; vide : toutes
};

/// Les univers de l'image en cours. Ils repartent vides à chaque image : ce qui n'est plus écrit revient au repos,
/// donc un nœud supprimé, éteint ou endormi éteint ses lampes sans rien faire.
class DmxUniverses {
public:
    static DmxUniverses& instance();

    /// Début d'une image, avant les nœuds.
    void begin();
    /// Écrit une valeur de 0 à 1. `universe` et `channel` comptent à partir de 1 ; `bytes` 2 : le canal fin suit.
    /// `intensity` : la plus haute gagne, et le noir l'éteint ; sinon la dernière écrite gagne.
    /// `weight` : part de la scène pendant un passage.
    /// `glide` : pendant un passage, la valeur va de l'une à l'autre (position, zoom, couleur) ; sinon elle change au milieu
    /// (motif, vitesse, programme). Sur deux octets, elle glisse toujours.
    /// Le zéro d'une intensité n'est pas toujours l'octet 0 : `base` est sa valeur à force nulle (1 sur un gradateur retourné, le bas
    /// de sa plage sinon) et `dark` celle de la lampe éteinte (sa plage fermée). `step` : elle est allumée ou éteinte, sans milieu.
    void write(const std::string& who, int universe, int channel, float value, int bytes, bool intensity, float weight = 1.0f, bool glide = false,
               float base = 0.0f, float dark = 0.0f, bool step = false);
    /// Des octets bruts, pour ce qui n'a pas de fiche.
    void writeRaw(const std::string& who, int universe, int channel, const std::uint8_t* values, int count, bool intensity = true, float weight = 1.0f);
    /// Fin d'une image : compose, applique pupitre et limite d'éclats, remet au fil d'envoi.
    void end();

    /// Le dernier univers composé (carte DMX) ; tout à zéro s'il n'existe pas.
    Universe shown(int universe) const;
    std::vector<int> used() const;
    /// Quelqu'un y écrit encore, à la différence d'un univers que plus rien n'emploie et qui reste envoyé.
    bool isFed(int universe) const;
    /// Qui tient ce canal, et les canaux tenus par deux nœuds à la fois.
    std::string ownerOf(int universe, int channel) const;
    struct Clash { int universe, channel; std::string first, second; };
    std::vector<Clash> clashes() const;

    std::vector<Route> routes() const;
    void setRoutes(std::vector<Route> routes);          ///< enregistrés dans les réglages du PC par l'appelant

    /// Le témoin d'envoi de chaque route, dans l'ordre de `routes()` : ce que le fil a vraiment envoyé (panneau Lights).
    struct Sent { double age = -1.0; float perSecond = 0.0f; std::string error; };   ///< `age` en secondes depuis le dernier envoi ; -1 : jamais
    std::vector<Sent> sent() const;

    /// Part à l'image du décor du nœud qui calcule, de 0 à 1 : ce que `weight` attend. 1 dans le décor commun.
    static float sceneShare();

    /// Une valeur sur deux octets qui ne se suivent pas : pan, tilt, pan fin, tilt fin. `fine` : canal de l'octet faible.
    void writeFine(const std::string& who, int universe, int channel, int fine, float value, bool intensity, float weight = 1.0f,
                   float base = 0.0f, float dark = 0.0f, bool step = false);
    /// La lumière que donne ce nœud, de 0 à 1, quand ses canaux ne la disent pas : des couleurs qui bougent sous un gradateur fixe,
    /// une force qui n'occupe qu'une plage. La limite d'éclats la compte à la place de la moyenne de ses canaux.
    void shine(const std::string& who, float light, float weight = 1.0f);
    /// Un nœud suit une console sur cet univers. Tant que personne n'y écrit après lui, BBFx ne l'envoie plus : deux sources
    /// se disputeraient les moteurs.
    void heed(int universe);

    // ── Sans univers du projet ── Les anciens nœuds Art-Net et Lua nomment un boîtier et son univers.
    /// L'univers du projet qui part déjà là-bas, sinon une page à part qui n'apparaît pas dans `used()`. 0 : rien ne peut y
    /// partir, et `problem` dit pourquoi (adresse illisible ou de diffusion, univers qui n'existe pas).
    int pageFor(const std::string& address, int remote, std::string* problem = nullptr);
    struct Direct { int universe; std::string address; int remote; };
    std::vector<Direct> direct() const;                 ///< ces pages à part
    /// Faux : la question d'accord n'a pas montré ce boîtier, rien n'y part (LightConsent). Appelé sous verrou. Vide : tous.
    std::function<bool(const std::string& address)> mayLeave;

    /// Des octets donnés une fois (Lua) à un boîtier : récrits à chaque image, dans le décor où ils ont été donnés, jusqu'au
    /// changement de projet ou à la fin de l'envoi. Ils suivent le boîtier, même si une route vers lui apparaît ou disparaît.
    void keep(const std::string& who, const std::string& address, int remote, int channel, const std::uint8_t* values, int count);
    void release(const std::string& address, int remote);   ///< ce boîtier n'est plus tenu par `keep`
    /// Un script y enverrait, l'envoi étant fermé : ce boîtier compte dans `direct`, et la question d'accord le montre, jusqu'au
    /// changement de projet. Rien n'est gardé de ce qu'il voulait envoyer.
    void ask(const std::string& address, int remote);
    void letGo() { mKept.clear(); }                     ///< plus rien n'est tenu par `keep` ; les moteurs gardent leur place
    void forget();                                      ///< au changement de projet : tout, la place des moteurs comprise

    /// Lumière totale composée, de 0 à 1, avant et après la limite d'éclats.
    float wantedLight() const { return mWanted; }
    float givenLight() const { return mGiven; }

    /// Durée de la dernière composition, en millisecondes.
    double getCost() const { return mCost; }

private:
    static constexpr int kDirect = 1'000'000;
    /// Le zéro d'un canal de lumière, en octets. Voir `write`.
    struct Zero { std::uint8_t base = 0, dark = 0; bool step = false; bool operator==(const Zero&) const = default; };
    /// Trois voix : décor commun, scène qui s'en va, scène à l'image. Dans une voix, la dernière écriture ou la plus haute.
    struct Voice { float value = 0.0f, weight = 0.0f; std::uint16_t who = 0, rival = 0; Zero zero; };
    enum class Part : std::uint8_t { whole, high, low };
    /// Ce que le câble doit porter, avant la limite d'éclats et le noir. Pendant un gel, il ne change plus.
    struct Asked {
        float value = 0.0f, force = 0.0f, glow = 0.0f;  // `force`, de -1 à 1, part du zéro ; `glow` : sa part de la lumière totale
        Part part = Part::whole;
        bool intensity = false;
        Zero zero;
    };
    struct Slot {
        Voice voices[3];
        std::uint32_t image = 0;                        // dernière image où quelqu'un l'a écrit
        std::uint8_t spoken = 0, last = 0;              // voix entendues ; la dernière
        Part part = Part::whole;
        bool intensity = false, glide = false;
        bool lit = false;                               // une lampe sans milieu (`step`) était allumée à l'image d'avant
        Zero zero;
        float held = 0.0f, force = 0.0f;
        Asked asked;
    };
    struct Page {
        std::array<Slot, 512> slots;
        Universe out{}, dark{};                         // ce qui part ; le même, lampes éteintes et moteurs en place
        std::uint32_t image = 0, heard = 0;             // dernière image où un nœud l'a écrit, où un nœud y a suivi une console
        double written = 0.0;
        bool composed = false;                          // née pendant un gel, elle n'a encore rien à dire
    };
    struct Kept { std::string who, address; int remote; std::map<int, std::uint8_t> values; std::weak_ptr<Stage> stage; bool common; };
    struct Light { float told = -1.0f, force = 0.0f; int count = 0; };      // d'un nœud : dite par `shine`, somme et nombre de ses canaux

    void place(Page& page, int channel, float value, Part part, bool intensity, bool glide, float weight, int voice, Zero zero);
    static int voiceOf();
    static float forceOf(const Voice& voice);
    std::uint16_t nameOf(const std::string& who);
    void mix(Slot& slot) const;
    void ask(Slot& slot, float level) const;
    float limit(float total, float flash, double now);
    const std::string* rivalOf(const Slot& slot, const std::string*& first) const;

    mutable std::mutex mGuard;                          // `out`, routes et pages à part
    std::map<int, Page> mPages;
    std::vector<Route> mRoutes;
    std::map<std::pair<std::string, int>, int> mDirect;
    std::set<int> mAsked;                               // celles de `mDirect` données par `ask`
    std::vector<Kept> mKept;
    std::vector<std::string> mNames{""};
    std::unordered_map<std::string, std::uint16_t> mNumbers;
    std::uint16_t mSpeaker = 0;
    std::uint32_t mImage = 1;
    std::vector<Light> mLights;                         // par nœud, dans l'ordre de `mNames`
    int mSpeakers = 0;                                  // combien de nœuds éclairent

    // Limite d'éclats
    double mClock = 0.0;
    std::uint64_t mSeen = 0;
    double mCost = 0.0;
    float mWanted = 0.0f, mGiven = 0.0f, mLow = 0.0f, mHigh = 0.0f;
    bool mFallen = true;
    std::vector<double> mRises;
};

} // namespace bbfx::light
