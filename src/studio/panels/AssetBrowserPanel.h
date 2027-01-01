#pragma once
#include "../../core/Language.h"

#include <imgui.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <functional>

namespace bbfx {

class TextureThumbnailCache;

/// Asset info descriptor for the Asset Browser.
struct AssetInfo {
    std::string name;        // ce qui est donné au nœud : nom de ressource ou chemin
    std::string type;        // "Mesh", "Texture", "Material", "Shader", "Particle", "Effect", "Video", "Preset", "Template"
    std::string label() const {
        if (type == "Effect") return Language::instance().choiceName("PostProcessNode", name);
        return type == "Video" ? name.substr(name.rfind('/') + 1) : name;
    }
    std::string description;
    std::vector<std::string> tags;
    int vertexCount = 0;     // meshes only
    int triangleCount = 0;   // meshes only
    int nodeCount = 0;       // presets only
};

/// Full-featured Asset Browser panel for BBFx Studio.
/// Provides category sidebar, grid/list views, search, tag filtering,
/// favorites, drag & drop, and info tooltips.
class AssetBrowserPanel {
public:
    AssetBrowserPanel();

    void render();
    /// La liste sera relue à la prochaine image.
    void refresh() { mNeedsRefresh = true; }
    /// Ajoute ce contenu aux favoris, ou l'en retire.
    void toggleFavorite(const AssetInfo& a);
    const std::string& favoritesFile() const { return mFavoritesPath; }

    void setThumbCache(TextureThumbnailCache* cache) { mThumbCache = cache; }

    /// Callback when user drops an asset onto the viewport.
    using DropCallback = std::function<void(const std::string& type, const std::string& name)>;
    void setDropCallback(DropCallback cb) { mDropCallback = std::move(cb); }
    /// Ouvre une matière dans l'éditeur de matières.
    void setEditMaterialCallback(std::function<void(const std::string&)> cb) { mEditMaterial = std::move(cb); }

    /// Last frame rendered count of Heritage entries (post-filter). Used by ABH-001.
    size_t heritageRenderedCount() const { return mHeritageRenderedCount; }

private:
    // ── Data ────────────────────────────────────────────────────────────
    void refreshAssets();
    std::vector<AssetInfo> mAllAssets;
    std::vector<const AssetInfo*> mFilteredAssets;     // favoris d'abord
    std::size_t mShownFavorites = 0;                    // combien de favoris en tête
    std::map<std::string, int> mCounts;                 // contenus par genre
    bool mNeedsRefresh = true;
    int mSeenVersion = 0;                               // celle des ressources à la dernière lecture
    bool mNeedsFilter = false;                          // un favori a changé

    // ── Categories ──────────────────────────────────────────────────────
    enum class Category { All, Meshes, Textures, Materials, Shaders, Particles, Effects, Videos, Presets, Templates };
    Category mSelectedCategory = Category::All;
    /// Genre des contenus d'une catégorie ; vide pour « All ».
    static std::string typeOf(Category category);
    int countByCategory(Category cat) const;

    // ── View mode ───────────────────────────────────────────────────────
    bool mGridView = true; // true=grid, false=list

    // ── Search ──────────────────────────────────────────────────────────
    char mSearchBuf[256] = {};

    // ── Tag filtering ───────────────────────────────────────────────────
    std::set<std::string> mAllTags;
    std::set<std::string> mActiveTags;

    // ── Favorites ───────────────────────────────────────────────────────
    std::set<std::string> mFavorites; // "Type:Name" keys
    void loadFavorites();
    void saveFavorites();
    bool isFavorite(const AssetInfo& a) const;
    std::string favoriteKey(const AssetInfo& a) const;

    // ── Rendering helpers ───────────────────────────────────────────────
    void renderSidebar();
    void renderToolbar();
    void renderRows(int columns, const std::function<void(const AssetInfo&, bool)>& item);
    void renderGrid();
    void renderList();
    void renderTooltip(const AssetInfo& a);
    void renderContextMenu(const AssetInfo& a);
    void applyFilters();

    // ── v3.5.2 Sprint S7 Lot Z — Heritage Pack section ──────────────────
    void renderHeritageSection();
    char mHeritageCategoryFilter[64] = "all";
    std::map<std::string, std::vector<std::string>> mHeritageGroups;    // noms par catégorie, pour le filtre d'alors
    std::string mHeritageGroupedBy;
    unsigned mHeritageGrouped = 0;                                      // changements du catalogue déjà vus
    std::size_t mHeritageHere = 0;
    bool mHeritageVisible = true; // tracked for ABH-001 assertion
    size_t mHeritageRenderedCount = 0; // updated each render of the section

    // ── Drag & drop ─────────────────────────────────────────────────────
    void beginDragDrop(const AssetInfo& a);

    // ── Dependencies ────────────────────────────────────────────────────
    TextureThumbnailCache* mThumbCache = nullptr;
    DropCallback mDropCallback;
    std::function<void(const std::string&)> mEditMaterial;

    // ── Favorites persistence path ──────────────────────────────────────
    std::string mFavoritesPath;
};

} // namespace bbfx
