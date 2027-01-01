#pragma once

#include "../light/DmxSocket.h"

#include <functional>
#include <set>
#include <string>
#include <vector>

/// L'accord pour envoyer aux vraies lampes, par projet et par PC, sur le modèle de CameraConsent.
namespace bbfx {

class AnimationNode;
struct ParamDef;

/// L'accord est retenu par l'empreinte du fichier du projet, refaite à chaque enregistrement. Contrairement à la caméra, il ne
/// rallume rien : à l'ouverture d'un projet l'envoi est toujours éteint, et l'accord dispense seulement de reposer la question.
/// Il vaut pour les boîtiers que la question a montrés. Un nœud qui en nomme un autre ensuite la fait revenir, et rien n'y part
/// avant la réponse ; les autres boîtiers continuent.
class LightConsent {
public:
    static LightConsent& instance();

    /// Un autre projet prend la place, ou BBFx se ferme : le noir part, puis plus rien.
    void reset();
    /// Ce fichier va être ouvert, ou vient d'être enregistré. Un contenu livré n'est pas un projet : rien ne s'y retient.
    void opened(const std::string& path);
    void saved(const std::string& path);
    /// Les nœuds du projet ouvert sont là : l'accord retenu vaut pour les boîtiers qu'ils nomment.
    void built();
    /// À chaque image : un boîtier nommé depuis la question la fait revenir.
    void follow();

    /// Le bouton d'envoi : coupe, rallume, ou pose la question. Dit ce qui manque.
    void press();
    /// La réponse à la question.
    void answer(bool yes);
    /// « Not now », ou la fenêtre refermée : ce qui partait déjà continue, les nouveaux boîtiers restent sans rien.
    void decline();
    bool isAgreed() const { return mAgreed; }
    bool isAsking() const { return mShow || mOnScreen; }
    void renderDialog();

    /// Le témoin de la barre de menus. Rien tant que le projet n'a pas d'appareil et que rien ne part.
    void renderLight();

    // ── Un spectacle sur plusieurs PC : un seul tient les lampes (SharedShow) ──
    /// Celui qui mène envoie aux lampes : ici, l'envoi se coupe et reste éteint. Vide : ce PC est libre d'envoyer.
    void leaveTo(const std::string& leader);
    const std::string& getHolder() const { return mHolder; }

    /// Pourquoi rien n'arrive aux lampes, ou pas à toutes, en une phrase ; vide si tout part.
    std::string whyNot() const;
    /// Au moins un boîtier reçoit : même si `whyNot` se plaint d'un autre, des lampes sont conduites.
    bool isReaching() const;
    /// Le mot du témoin : « Lamps on » dès que l'envoi sort de ce PC, même si un boîtier manque. Quelqu'un peut s'y fier pour approcher.
    static const char* lightText();
    /// Une ligne allumée qui a une destination, ou un nœud qui nomme son boîtier.
    static bool hasRoute();
    /// Le réglage où ce nœud nomme lui-même son boîtier ; nul pour les autres nœuds.
    static ParamDef* boxSetting(AnimationNode& node);

    std::function<void()> onBoxes;              ///< montre le panneau Lights, onglet des boîtiers
    std::function<void()> onPanel;              ///< montre le panneau Lights

private:
    /// Un boîtier nommé par un nœud ou un script, et son premier univers.
    struct Box { std::string address; int universe; light::Endpoint at; };
    LightConsent();
    void send(bool on);
    static std::vector<Box> named();            // par les nœuds, scènes endormies comprises
    static std::vector<Box> boxes();            // les mêmes, et ceux d'un script
    std::vector<Box> unseen() const;            // ceux que la question n'a pas montrés
    void seeRoutes();
    void remember(const std::string& path);

    bool mAgreed = false, mSending = false;     // le oui ; l'envoi en cours vient de lui, pas d'un essai
    bool mShow = false, mOnScreen = false, mClose = false;      // la fenêtre est à ouvrir ; elle est ouverte ; elle est à fermer
    std::set<light::Endpoint> mBoxes, mRefused; // boîtiers acceptés ; refusés pendant l'envoi
    std::string mHolder;
    std::string mPath;                          // fichier du projet ouvert ; vide : pas encore enregistré
    std::string mMark;                          // son empreinte dans les réglages
};

} // namespace bbfx
