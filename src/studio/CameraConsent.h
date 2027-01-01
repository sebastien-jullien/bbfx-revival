#pragma once

#include <string>
#include <vector>

namespace bbfx {

/// L'accord de l'utilisateur pour les caméras (OBJ-380-306) : la question, le témoin, et la mémoire des projets acceptés.
///
/// L'accord vaut pour un projet, sur ce PC : il est retenu par l'empreinte de son fichier, refaite à chaque
/// enregistrement. Un fichier reçu d'ailleurs a une autre empreinte, et la question est posée.
class CameraConsent {
public:
    /// Un autre projet prend la place : rien n'est accordé.
    void reset();
    /// Ce fichier vient d'être ouvert, ou enregistré.
    void opened(const std::string& path);
    void saved(const std::string& path);

    /// Une fois par image : pose la question quand un nœud veut une caméra et qu'il y en a une.
    void follow(bool performing, bool exporting);
    /// La réponse, donnée par la fenêtre, le témoin ou une carte de l'assistant.
    void answer(bool yes);
    /// Un programme d'IA vient d'ajouter une caméra : c'est à lui de demander, par une carte.
    void leaveToCard();

    void renderDialog();
    /// Le témoin : dans la barre de menus, ou posé sur l'image quand elle n'est pas là.
    void renderLight(bool inBar);

    bool isAsking() const { return mShow || mOnScreen; }
    /// Un nœud allumé montre une caméra, ou en veut une.
    bool isWanted() const { return mWanted; }
    /// Quelqu'un est filmé, ou sa dernière image est encore montrée.
    static bool isSomeoneShown();

private:
    /// Asked : la question est posée, par la fenêtre ou par une carte. Sans réponse, elle vaut un refus.
    enum class Answer { None, Told, Asked, Yes, No };
    void press();

    Answer mAnswer = Answer::None;
    std::string mPath;      // fichier du projet ouvert ; vide s'il n'a pas de nom
    bool mWanted = false;
    bool mShow = false, mOnScreen = false;      // la fenêtre est à ouvrir ; elle est ouverte
};

} // namespace bbfx
