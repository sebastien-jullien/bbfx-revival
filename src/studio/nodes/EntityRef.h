#pragma once

#include <cstdint>

namespace Ogre { class Entity; }

namespace bbfx {

/// Référence à l'objet 3D d'un SceneObjectNode, qui se vide d'elle-même quand cet objet
/// disparaît : nœud supprimé, ou maillage changé (l'objet est alors recréé).
///
/// Un effet qui garde un `Ogre::Entity*` brut d'une image à l'autre finit par écrire dans
/// de la mémoire libérée. Toute référence conservée passe par cette classe.
class EntityRef {
public:
    EntityRef() = default;
    explicit EntityRef(const Ogre::Entity* entity) { reset(entity); }

    void reset(const Ogre::Entity* entity = nullptr);
    /// L'objet visé, ou nullptr s'il n'existe plus.
    Ogre::Entity* get() const;
    explicit operator bool() const { return get() != nullptr; }

    /// Tenue du registre, par le propriétaire de l'objet seulement.
    static void born(const Ogre::Entity* entity);
    static void died(const Ogre::Entity* entity);

private:
    const Ogre::Entity* mEntity = nullptr;
    std::uint64_t mSerial = 0;   // une adresse peut resservir : le numéro, jamais
};

} // namespace bbfx
