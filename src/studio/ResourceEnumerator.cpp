#include "ResourceEnumerator.h"
#include "MaterialEdits.h"
#include "../fx/PostProcessEffect.h"
#include "../core/UserPaths.h"
#include <OgreMeshManager.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <OgreTexture.h>
#include <OgreResourceGroupManager.h>
#include <OgreParticleSystemManager.h>
#include <algorithm>
#include <array>
#include <filesystem>
#include <functional>
#include <iterator>
#include <set>

namespace bbfx {

namespace {
int sVersion = 1;       // change à chaque ressource ajoutée ou retirée

/// Une liste relevée une fois, refaite seulement quand les ressources ont changé.
struct Listing {
    std::vector<std::string> names;
    int version = 0;

    template <class Read> const std::vector<std::string>& get(const Read& read) {
        if (version != sVersion) {
            version = sVersion;
            names = read();
            std::sort(names.begin(), names.end());
            names.erase(std::unique(names.begin(), names.end()), names.end());
        }
        return names;
    }
};
} // namespace

void ResourceEnumerator::invalidateCache() { ++sVersion; }
int ResourceEnumerator::version() { return sVersion; }

static std::vector<std::string> scanResourceGroup(const std::string& pattern, const std::function<bool(const std::string&)>& keeps = {}) {
    std::vector<std::string> result;
    auto& rgm = Ogre::ResourceGroupManager::getSingleton();
    auto files = rgm.findResourceNames("General", pattern);
    for (auto& f : *files)
        if (!keeps || keeps(f)) result.push_back(f);        // le tri ne vaut que pour ce qui est livré : un plugin nomme ses fichiers comme il veut

    // v3.5 Lot C: also scan every per-plugin resource group ("Plugin_<id>")
    // so AssetBrowser shows shaders/textures/materials contributed by
    // enabled plugins.
    for (const auto& g : rgm.getResourceGroups()) {
        if (g.rfind("Plugin_", 0) != 0) continue;
        if (!rgm.isResourceGroupInitialised(g)) continue;
        auto pluginFiles = rgm.findResourceNames(g, pattern);
        for (auto& f : *pluginFiles) result.push_back(f);
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

/// Tous les fichiers de ces sortes, les uns après les autres.
static std::vector<std::string> scanAll(std::initializer_list<const char*> patterns, const std::function<bool(const std::string&)>& keeps = {}) {
    std::vector<std::string> all;
    for (const char* pattern : patterns) {
        auto files = scanResourceGroup(pattern, keeps);
        all.insert(all.end(), std::make_move_iterator(files.begin()), std::make_move_iterator(files.end()));
    }
    return all;
}

const std::vector<std::string>& ResourceEnumerator::listMeshes() {
    static Listing listing;
    return listing.get([] {
        auto names = scanResourceGroup("*.mesh");
        // Les formes calculées n'ont pas de fichier.
        for (const auto& [handle, mesh] : Ogre::MeshManager::getSingleton().getResourceIterator()) names.push_back(mesh->getName());
        return names;
    });
}

const std::vector<std::string>& ResourceEnumerator::listTextures() {
    static Listing listing;
    return listing.get([] { return scanAll({"*.png", "*.jpg", "*.tga", "*.dds", "*.bmp"}); });
}

/// Vrai si une matière s'applique à un objet. Les autres sont au programme : effets d'image, ombres, textes, essaims,
/// rubans, outils d'OGRE. Elles ne donnent rien sur un objet, et se demandent toujours par leur nom.
static bool suitsObjects(const Ogre::Material& material) {
    static const char* tools[] = {"Ogre/Compositor/", "Ogre/Debug/", "Ogre/Stencil", "Ogre/TextureShadow",
                                  "Core/", "Cursor/", "Debug_", "bbfx/", "BBFx/SkyAround"};
    const auto& name = material.getName();
    if (std::any_of(std::begin(tools), std::end(tools), [&](const char* tool) { return name.starts_with(tool); })) return false;
    if (!material.getNumTechniques() || !material.getTechnique(0)->getNumPasses()) return true;
    const auto* pass = material.getTechnique(0)->getPass(0);
    if (!pass->hasVertexProgram()) return true;
    // Nos programmes de points dessinent chacun une forme à eux, sauf celui des matières physiques.
    const auto& program = pass->getVertexProgramName();
    return !program.starts_with("StdQuad") && (!program.starts_with("BBFx/") || program == "BBFx/MatterVertex");
}

const std::vector<std::string>& ResourceEnumerator::listMaterials() {
    static Listing listing;
    return listing.get([] {
        std::vector<std::string> names;
        // Sans fichier d'origine, c'est une copie qu'un nœud a faite pour lui, sauf ce que l'utilisateur a créé.
        for (const auto& [handle, material] : Ogre::MaterialManager::getSingleton().getResourceIterator())
            if (const auto& name = material->getName(); (!material->getOrigin().empty() && suitsObjects(static_cast<const Ogre::Material&>(*material)))
                                                        || name == "BaseWhite" || MaterialEdits::instance().isCreated(name)) names.push_back(name);
        return names;
    });
}

const std::vector<std::string>& ResourceEnumerator::listParticleTemplates() {
    static Listing listing;
    return listing.get([] {
        std::vector<std::string> names;
        for (const auto& [name, system] : Ogre::ParticleSystemManager::getSingleton().getTemplateIterator()) names.push_back(name);
        return names;
    });
}

const std::vector<std::string>& ResourceEnumerator::listCompositors() {
    static Listing listing;
    return listing.get([] {
        std::vector<std::string> names;
        for (const auto& effect : getAvailableEffects()) names.push_back(effect.name);
        return names;
    });
}

static bool isBBFxShader(const std::string& name) {
    // Filter out OGRE internal / compositor shaders — keep only BBFx effect shaders
    static const char* internalPrefixes[] = {
        "SGXLib_", "RTSLib_", "RTSS",
        "Shadow", "StdQuad_", "GLSL_GL3",
        "Ogre", "OldTV", "Glass",
        "selection_highlight",
        "BlackAndWhite", "Blur", "DOF_",
        "Embossed", "FFPLib_", "FFPTransform",
        "Laplace", "Tiling", "HeatVision",
        "Invert_", "Posterize_",
        "ASCII_", "Halftone_", "stage_", "perlin_deform"
    };
    for (auto* prefix : internalPrefixes) {
        if (name.find(prefix) == 0) return false;
    }
    return true;
}

const std::vector<std::string>& ResourceEnumerator::listShaders() {
    static Listing listing;
    return listing.get([] {
        // Le dossier « show » porte les programmes dont BBFx se sert lui-même (image, ombres, fluides…) : rien à en faire sur un objet.
        std::set<std::string> own;
        for (const char* pattern : {"*.frag", "*.vert", "*.glsl"}) {
            const auto files = Ogre::ResourceGroupManager::getSingleton().findResourceFileInfo("General", pattern);
            for (const auto& file : *files) {
                auto folder = file.archive ? file.archive->getName() : std::string();
                if (folder.ends_with('/')) folder.pop_back();
                if (folder.ends_with("shaders/show")) own.insert(file.filename);
            }
        }
        return scanAll({"*.frag", "*.vert", "*.glsl"}, [&](const std::string& name) { return isBBFxShader(name) && !own.contains(name); });
    });
}

static std::vector<std::string> scanDir(const std::string& dir, const char* extension = ".lua") {
    std::vector<std::string> result;
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) return result;
    for (auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file() || entry.path().extension() != extension) continue;
        std::string name = entry.path().stem().string();
        if (!name.empty() && name[0] != '_') result.push_back(name);
    }
    std::sort(result.begin(), result.end());
    return result;
}

namespace {
const std::string kDeliveredPresets = "lua/presets", kDeliveredScenes = "lua/scenes";      // effets et scènes jouables
std::string savedPresets() { return UserPaths::documentsDir("presets").string(); }
std::string writtenScenes() { return UserPaths::documentsDir("scenes").string(); }        // voir SceneCode
/// Un preset personnel qui porte le nom d'un livré se demande par ce nom-là : ni l'un ni l'autre n'est caché.
const std::string kMine = " (mine)";
constexpr const char* kSceneFile = ".bbfx-scene";         // une scène gardée par « Enregistrer dans un fichier de scène »
} // namespace

const std::vector<std::string>& ResourceEnumerator::listPresets() {
    static std::vector<std::string> sPresets;
    static std::array<std::filesystem::file_time_type, 4> scanned;
    std::error_code ec;
    const std::array changed{std::filesystem::last_write_time(kDeliveredPresets, ec),
                             std::filesystem::last_write_time(kDeliveredScenes, ec),
                             std::filesystem::last_write_time(savedPresets(), ec),
                             std::filesystem::last_write_time(writtenScenes(), ec)};
    if (sPresets.empty() || changed != scanned) {
        scanned = changed;
        sPresets = scanDir(kDeliveredPresets);
        for (auto& name : scanDir(kDeliveredScenes)) sPresets.push_back(std::move(name));
        std::sort(sPresets.begin(), sPresets.end());
        for (const auto& folder : {savedPresets(), writtenScenes()})
            for (const auto& name : scanDir(folder)) sPresets.push_back(nameOfPreset(folder + "/" + name + ".lua"));
        for (const auto& name : scanDir(writtenScenes(), kSceneFile)) sPresets.push_back(nameOfPreset(writtenScenes() + "/" + name + kSceneFile));
        std::sort(sPresets.begin(), sPresets.end());
        sPresets.erase(std::unique(sPresets.begin(), sPresets.end()), sPresets.end());
    }
    return sPresets;
}

std::string ResourceEnumerator::presetFile(const std::string& name) {
    // Un nom, jamais un chemin : il arrive aussi du réseau (OSC) et des projets.
    if (name.empty() || name.find_first_of("/\\:") != std::string::npos) return {};
    const auto in = [](const std::vector<std::string>& folders, const std::string& wanted) {
        std::vector<std::string> files;
        std::error_code ec;
        for (const auto& folder : folders) {
            if (std::string file = folder + "/" + wanted + ".lua"; std::filesystem::exists(file, ec)) files.push_back(file);
            if (std::string file = folder + "/" + wanted + kSceneFile; folder == writtenScenes() && std::filesystem::exists(file, ec)) files.push_back(file);
        }
        return files;
    };
    const std::vector<std::string> own{savedPresets(), writtenScenes()}, all{kDeliveredPresets, kDeliveredScenes, own[0], own[1]};
    if (const auto files = in(all, name); !files.empty()) return files.front();
    if (name.ends_with(kMine)) {
        // Celui que le nom simple ne rend pas : un preset et une scène de l'utilisateur peuvent porter le même.
        const auto plain = name.substr(0, name.size() - kMine.size());
        const auto mine = in(own, plain);
        for (const auto& file : mine)
            if (file != in(all, plain).front()) return file;
        if (!mine.empty()) return mine.front();
    }
    return savedPresetFile(name);
}

bool ResourceEnumerator::isMyScene(const std::string& name) { return presetFile(name).starts_with(writtenScenes()); }

std::string ResourceEnumerator::nameOfPreset(const std::string& file) {
    const std::filesystem::path path(file);
    const auto name = path.stem().string();
    return std::filesystem::path(presetFile(name)) == path ? name : name + kMine;
}

std::string ResourceEnumerator::savedPresetFile(const std::string& name) {
    return savedPresets() + "/" + name + ".lua";
}

const std::vector<std::string>& ResourceEnumerator::listTemplates() {
    static const std::vector<std::string> templates = scanDir("lua/templates");
    return templates;
}

std::vector<std::string> ResourceEnumerator::listDemos() {
    const std::string suffix = "_builder";
    std::vector<std::string> demos;
    for (const auto& name : scanDir("lua/demos/projects"))
        if (name.starts_with("demo_") && name.ends_with(suffix)) demos.push_back(name.substr(0, name.size() - suffix.size()));
    return demos;
}

const std::vector<std::string>& ResourceEnumerator::listPostProcessEffects() {
    return listCompositors();
}

} // namespace bbfx
