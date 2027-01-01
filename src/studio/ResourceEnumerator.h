#pragma once

#include <string>
#include <vector>

namespace bbfx {

/// Enumerates available OGRE resources for Inspector dropdown population.
/// Results are cached and refreshed on demand.
class ResourceEnumerator {
public:
    static const std::vector<std::string>& listMeshes();
    static const std::vector<std::string>& listTextures();
    static const std::vector<std::string>& listMaterials();
    static const std::vector<std::string>& listParticleTemplates();
    static const std::vector<std::string>& listCompositors();
    static const std::vector<std::string>& listShaders();
    static const std::vector<std::string>& listPresets();
    /// Fichier d'un preset : livré (`lua/presets`, `lua/scenes`), sinon enregistré ou écrit par l'utilisateur.
    static std::string presetFile(const std::string& name);
    /// Ce nom est celui d'une scène de l'utilisateur, écrite ou gardée dans un fichier.
    static bool isMyScene(const std::string& name);
    /// Le nom sous lequel ce fichier de l'utilisateur se demande.
    static std::string nameOfPreset(const std::string& file);
    /// Où enregistrer un preset : `Documents\BBFx\presets`.
    static std::string savedPresetFile(const std::string& name);
    static const std::vector<std::string>& listTemplates();
    /// Démos livrées, chacune construite par son script `lua/demos/projects/<nom>_builder.lua`.
    static std::vector<std::string> listDemos();
    /// Alias for listCompositors() — semantic name for post-process effects.
    static const std::vector<std::string>& listPostProcessEffects();

    /// Invalidate all caches (call after resource reload)
    static void invalidateCache();
    /// Avance à chaque ressource ajoutée ou retirée.
    static int version();
};

} // namespace bbfx
