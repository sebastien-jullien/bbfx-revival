#pragma once

#include <OgreResourceGroupManager.h>

#include <string>
#include <utility>

namespace bbfx {

/// Le groupe et le nom d'un fichier de contenu. « auteur.plugin/chemin » désigne le fichier de ce plugin-là, et de lui
/// seul. Tout autre nom se cherche dans les contenus communs, puis chez les plugins, comme dans les projets d'avant.
inline std::pair<std::string, std::string> contentPlace(const std::string& name) {
    auto& groups = Ogre::ResourceGroupManager::getSingleton();
    if (const auto slash = name.find('/'); slash != std::string::npos)
        if (const auto own = "Plugin_" + name.substr(0, slash); groups.resourceGroupExists(own)) return {own, name.substr(slash + 1)};
    const std::string common = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    if (groups.resourceExists(common, name) || !groups.resourceExistsInAnyGroup(name)) return {common, name};
    return {groups.findGroupContainingResource(name), name};
}

inline bool contentExists(const std::string& name) {
    const auto [group, file] = contentPlace(name);
    return Ogre::ResourceGroupManager::getSingleton().resourceExists(group, file);
}

} // namespace bbfx
