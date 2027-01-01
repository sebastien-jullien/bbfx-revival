#pragma once

#include <functional>
#include <string>

namespace bbfx::light {

/// Sous ce niveau, une lampe qui n'a pas de milieu est éteinte, à l'image comme en vrai.
inline constexpr float kLeastLit = 0.02f;

/// Le pupitre : ce qui s'applique au-dessus de tout, à l'image comme au câble.
class Desk {
public:
    static Desk& instance();

    float master = 1.0f;                                ///< de 0 à 1
    bool blackout = false;                              ///< intensités à zéro ; les moteurs ne bougent pas
    bool frozen = false;                                ///< le câble garde sa dernière valeur ; l'image continue
    float flashLimit = 4.0f;                            ///< éclats par seconde au plus, sur la lumière totale ; 0 : sans limite
    /// Ce qui multiplie toute intensité cette image.
    float level() const { return blackout ? 0.0f : master; }

    // ── Envoi aux vraies lampes ──
    bool isSending() const { return mSending; }
    /// Demandé par l'utilisateur seulement (LightConsent). Le noir part avant de se taire.
    void setSending(bool sending);
    /// Faux pendant un export, une relecture à pas fixe ou avec BBFX_DMX=off : rien ne part, quoi que dise `isSending`.
    bool mayReach() const;
    /// Pourquoi une valeur donnée maintenant n'irait pas aux lampes : accord absent, réseau coupé. Vide sinon, export compris.
    std::string whyClosed() const;

    /// Un nœud à montrer dans la vue et en vrai : allumé plein, fixe. Vide : aucun.
    std::string located;
    int locatedLamp = -1;                               ///< un seul appareil du nœud ; -1 : tous

    /// Éclat général, vrai tant qu'il est tenu (pad, touche, partition, OSC) : FixtureNode donne à tout appareil sa pleine
    /// intensité, dans sa couleur, quel que soit son gradateur. Maître et noir l'emportent.
    bool flash = false;

    /// Éclats par seconde qu'on a le droit de demander au canal « stroboscope » d'un appareil : la limite s'y applique aussi,
    /// et le câble ne peut pas la mesurer, puisque c'est l'appareil qui clignote.
    float flashes(float wanted) const { return flashLimit > 0.0f && wanted > flashLimit ? flashLimit : wanted; }

    /// Jusqu'où les paquets vont, selon la variable BBFX_DMX : `off` rien, `local` ce PC seulement, sinon le réseau.
    enum class Reach { none, local, all };
    static Reach reach();
    static void setReach(Reach reach);                  ///< pour les essais

private:
    bool mSending = false;
};

} // namespace bbfx::light
