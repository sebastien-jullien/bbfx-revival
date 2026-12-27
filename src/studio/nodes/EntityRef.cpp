#include "EntityRef.h"

#include <unordered_map>

namespace bbfx {

namespace {
// Objets vivants et leur numéro. Fil principal seulement, comme toute la scène 3D.
std::unordered_map<const Ogre::Entity*, std::uint64_t> sAlive;
std::uint64_t sNextSerial = 0;
}

void EntityRef::born(const Ogre::Entity* entity) {
    if (entity) sAlive[entity] = ++sNextSerial;
}

void EntityRef::died(const Ogre::Entity* entity) {
    sAlive.erase(entity);
}

void EntityRef::reset(const Ogre::Entity* entity) {
    const auto it = sAlive.find(entity);
    mEntity = it != sAlive.end() ? entity : nullptr;
    mSerial = it != sAlive.end() ? it->second : 0;
}

Ogre::Entity* EntityRef::get() const {
    const auto it = sAlive.find(mEntity);
    return it != sAlive.end() && it->second == mSerial ? const_cast<Ogre::Entity*>(mEntity) : nullptr;
}

} // namespace bbfx
