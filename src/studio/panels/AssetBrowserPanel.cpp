#include "AssetBrowserPanel.h"
#include "PanelText.h"
#include "../../core/FolderOrder.h"
#include "../../core/UserPaths.h"
#include "../ResourceEnumerator.h"
#include "../../record/VideoImport.h"
#include "../TextureThumbnailCache.h"
#include "../../core/AssetManifest.h"
#include <OgreResourceGroupManager.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <cctype>
#include <cstring>
#include <map>

namespace bbfx {

// ── Helpers ──────────────────────────────────────────────────────────────

static bool containsCI(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) return true;
    auto it = std::search(haystack.begin(), haystack.end(),
                          needle.begin(), needle.end(),
                          [](char a, char b) { return std::tolower(a) == std::tolower(b); });
    return it != haystack.end();
}

// ── Construction ─────────────────────────────────────────────────────────

AssetBrowserPanel::AssetBrowserPanel() {
    mFavoritesPath = UserPaths::settingsFile("bbfx_favorites.json").string();
    loadFavorites();
}

// ── Favorites persistence ────────────────────────────────────────────────

std::string AssetBrowserPanel::favoriteKey(const AssetInfo& a) const {
    return a.type + ":" + a.name;
}

bool AssetBrowserPanel::isFavorite(const AssetInfo& a) const {
    return mFavorites.count(favoriteKey(a)) > 0;
}

void AssetBrowserPanel::toggleFavorite(const AssetInfo& a) {
    auto key = favoriteKey(a);
    if (mFavorites.count(key))
        mFavorites.erase(key);
    else
        mFavorites.insert(key);
    saveFavorites();
    mNeedsFilter = true;
}

void AssetBrowserPanel::loadFavorites() {
    std::ifstream f(mFavoritesPath);
    if (!f.is_open()) return;
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty()) mFavorites.insert(line);
    }
}

void AssetBrowserPanel::saveFavorites() {
    std::ofstream f(mFavoritesPath);
    if (!f.is_open()) return;
    for (auto& key : mFavorites) f << key << "\n";
}

// ── Asset discovery ──────────────────────────────────────────────────────

void AssetBrowserPanel::refreshAssets() {
    mAllAssets.clear();
    mAllTags.clear();

    // Meshes
    for (auto& name : ResourceEnumerator::listMeshes()) {
        AssetInfo a;
        a.name = name;
        a.type = "Mesh";
        a.description = "3D mesh resource";
        a.tags = {"geometry", "mesh"};
        mAllAssets.push_back(std::move(a));
    }

    // Textures
    for (auto& name : ResourceEnumerator::listTextures()) {
        AssetInfo a;
        a.name = name;
        a.type = "Texture";
        a.description = "Texture image";
        a.tags = {"texture", "image"};
        mAllAssets.push_back(std::move(a));
    }

    // Materials
    for (auto& name : ResourceEnumerator::listMaterials()) {
        AssetInfo a;
        a.name = name;
        a.type = "Material";
        a.description = "OGRE material";
        a.tags = {"material"};
        mAllAssets.push_back(std::move(a));
    }

    // Shaders
    for (auto& name : ResourceEnumerator::listShaders()) {
        AssetInfo a;
        a.name = name;
        a.type = "Shader";
        a.description = "GLSL shader";
        a.tags = {"shader", "gpu"};
        mAllAssets.push_back(std::move(a));
    }

    // Particle templates
    for (auto& name : ResourceEnumerator::listParticleTemplates()) {
        AssetInfo a;
        a.name = name;
        a.type = "Particle";
        a.description = "Particle system template";
        a.tags = {"particle", "fx"};
        mAllAssets.push_back(std::move(a));
    }

    // Post-process effects (compositors)
    for (auto& name : ResourceEnumerator::listCompositors()) {
        AssetInfo a;
        a.name = name;
        a.type = "Effect";
        a.description = "Post-process compositor effect";
        a.tags = {"effect", "compositor", "postprocess"};
        mAllAssets.push_back(std::move(a));
    }

    for (const auto& path : VideoImport::list()) {
        AssetInfo a;
        a.name = path;
        a.type = "Video";
        a.description = "Video";
        a.tags = {"video"};
        mAllAssets.push_back(std::move(a));
    }

    for (const auto& name : ResourceEnumerator::listPresets()) {
        AssetInfo a;
        a.name = name;
        a.type = "Preset";
        a.description = "Lua preset graph";
        a.tags = {"preset"};
        mAllAssets.push_back(std::move(a));
    }

    // Templates (scan lua/templates/)
    {
        std::error_code ec;
        const std::string dir = "lua/templates";
        if (std::filesystem::is_directory(dir, ec)) {
            for (const auto& entry : entriesOf(dir)) {
                if (!entry.is_regular_file() || entry.path().extension() != ".lua") continue;
                std::string name = entry.path().stem().string();
                if (name.empty() || name[0] == '_') continue;
                AssetInfo a;
                a.name = name;
                a.type = "Template";
                a.description = "Project template";
                a.tags = {"template"};
                mAllAssets.push_back(std::move(a));
            }
        }
    }

    // Collect all tags
    mCounts.clear();
    for (auto& a : mAllAssets) {
        ++mCounts[a.type];
        for (auto& t : a.tags) mAllTags.insert(t);
    }

    mNeedsRefresh = false;
    applyFilters();
}

// ── Filtering ────────────────────────────────────────────────────────────

std::string AssetBrowserPanel::typeOf(Category category) {
    switch (category) {
        case Category::Meshes:    return "Mesh";
        case Category::Textures:  return "Texture";
        case Category::Materials: return "Material";
        case Category::Shaders:   return "Shader";
        case Category::Particles: return "Particle";
        case Category::Effects:   return "Effect";
        case Category::Videos:    return "Video";
        case Category::Presets:   return "Preset";
        case Category::Templates: return "Template";
        default:                  return {};
    }
}

int AssetBrowserPanel::countByCategory(Category cat) const {
    if (cat == Category::All) return static_cast<int>(mAllAssets.size());
    const auto known = mCounts.find(typeOf(cat));
    return known == mCounts.end() ? 0 : known->second;
}

void AssetBrowserPanel::applyFilters() {
    mFilteredAssets.clear();

    const std::string search(mSearchBuf), wanted = typeOf(mSelectedCategory);

    // Separate favorites and non-favorites
    std::vector<const AssetInfo*> favs, normals;

    for (auto& a : mAllAssets) {
        // Category filter
        if (!wanted.empty() && a.type != wanted) continue;

        // Search filter (name, description, tags)
        if (!search.empty()) {
            bool match = containsCI(a.name, search) || containsCI(a.description, search);
            if (!match) {
                for (auto& t : a.tags) {
                    if (containsCI(t, search)) { match = true; break; }
                }
            }
            if (!match) continue;
        }

        // Tag filter (AND)
        if (!mActiveTags.empty()) {
            bool allMatch = true;
            for (auto& tag : mActiveTags) {
                bool found = false;
                for (auto& t : a.tags) {
                    if (t == tag) { found = true; break; }
                }
                if (!found) { allMatch = false; break; }
            }
            if (!allMatch) continue;
        }

        if (isFavorite(a))
            favs.push_back(&a);
        else
            normals.push_back(&a);
    }

    // Favorites first, then normal
    mShownFavorites = favs.size();
    mFilteredAssets.reserve(favs.size() + normals.size());
    for (auto* p : favs) mFilteredAssets.push_back(p);
    for (auto* p : normals) mFilteredAssets.push_back(p);
}

// ── Main render ──────────────────────────────────────────────────────────

void AssetBrowserPanel::render() {
    if (mNeedsRefresh) refreshAssets();
    else if (mNeedsFilter) applyFilters();
    mNeedsFilter = false;

    ImGui::SetNextWindowSizeConstraints({400, 300}, {2000, 1500});
    if (!ImGui::Begin("Asset Browser")) {
        ImGui::End();
        return;
    }

    // Layout: sidebar left (200px) + main area right
    float sidebarWidth = 200.0f;

    // Sidebar
    ImGui::BeginChild("##ABSidebar", {sidebarWidth, 0}, ImGuiChildFlags_Borders);
    renderSidebar();
    ImGui::EndChild();

    ImGui::SameLine();

    // Main area
    ImGui::BeginChild("##ABMain", {0, 0});
    renderToolbar();
    if (auto& videos = VideoImport::instance(); videos.isBusy())
        ImGui::ProgressBar(videos.getProgress(), {-1.0f, 0.0f}, ("Converting " + videos.getCurrent()).c_str());
    ImGui::Separator();
    if (mGridView)
        renderGrid();
    else
        renderList();
    ImGui::EndChild();

    ImGui::End();
}

// ── Sidebar ──────────────────────────────────────────────────────────────

void AssetBrowserPanel::renderSidebar() {
    ImGui::TextUnformatted("Categories");
    ImGui::Separator();

    struct CatEntry { Category cat; const char* label; };
    static const CatEntry categories[] = {
        {Category::All,       "All"},
        {Category::Meshes,    "Meshes"},
        {Category::Textures,  "Textures"},
        {Category::Materials, "Materials"},
        {Category::Shaders,   "Shaders"},
        {Category::Particles, "Particles"},
        {Category::Effects,   "Effects"},
        {Category::Videos,    "Videos"},
        {Category::Presets,   "Presets"},
        {Category::Templates, "Templates"},
    };

    for (auto& [cat, label] : categories) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "%s (%d)", label, countByCategory(cat));
        bool selected = (mSelectedCategory == cat);
        if (ImGui::Selectable(buf, selected)) {
            mSelectedCategory = cat;
            applyFilters();
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextUnformatted("Tags");
    ImGui::Separator();

    for (auto& tag : mAllTags) {
        bool active = mActiveTags.count(tag) > 0;
        if (ImGui::Selectable(tag.c_str(), active)) {
            if (active)
                mActiveTags.erase(tag);
            else
                mActiveTags.insert(tag);
            applyFilters();
        }
    }

    if (!mActiveTags.empty()) {
        ImGui::Spacing();
        if (ImGui::SmallButton("Clear Tags")) {
            mActiveTags.clear();
            applyFilters();
        }
    }

    // v3.5.2 Sprint S7 Lot Z — Heritage Pack section.
    ImGui::Spacing();
    ImGui::Separator();
    renderHeritageSection();
}

// v3.5.2 Sprint S7 Lot Z — Heritage Pack browser inside the AssetBrowser sidebar.
// Lists manifest entries grouped by `category`. Drag-and-drop payload `HERITAGE_TEXTURE`
// carries the logical name; drop targets (e.g. NodeEditor canvas) auto-create a
// MaterialBridgeNode resolving the texture via `bbfx::AssetManifest::resolveAndLoad`.
void AssetBrowserPanel::renderHeritageSection() {
    auto& mf = AssetManifest::instance();
    size_t total = mf.entryCount();

    // Le catalogue nomme aussi des images à télécharger : seules celles qui sont là se posent.
    if (total != mHeritageGrouped || mHeritageGroupedBy != mHeritageCategoryFilter) {
        mHeritageGrouped = total;
        mHeritageGroupedBy = mHeritageCategoryFilter;
        mHeritageGroups.clear();
        mHeritageHere = 0;
        for (const auto& [name, entry] : mf.getEntries()) {
            if (entry.filename.empty() || !Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(entry.filename)) continue;
            ++mHeritageHere;
            if (mHeritageGroupedBy == "all" || entry.category == mHeritageGroupedBy)
                mHeritageGroups[entry.category.empty() ? "uncategorized" : entry.category].push_back(name);
        }
    }
    if (!mHeritageHere) {       // rien de livré : pas de rubrique vide
        mHeritageVisible = false;
        mHeritageRenderedCount = 0;
        return;
    }

    char hdr[128];
    std::snprintf(hdr, sizeof(hdr), "Heritage Pack (%zu)", mHeritageHere);
    mHeritageVisible = true;

    if (!ImGui::CollapsingHeader(hdr, ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    // Filter combo
    static const char* kCats[] = {"all", "organic", "cosmic", "geometric", "mask", "gray_pair", "video"};
    if (ImGui::BeginCombo("##heritage_cat", mHeritageCategoryFilter)) {
        for (auto* c : kCats) {
            bool sel = std::strcmp(c, mHeritageCategoryFilter) == 0;
            if (ImGui::Selectable(c, sel)) {
                std::strncpy(mHeritageCategoryFilter, c, sizeof(mHeritageCategoryFilter) - 1);
                mHeritageCategoryFilter[sizeof(mHeritageCategoryFilter) - 1] = '\0';
            }
        }
        ImGui::EndCombo();
    }

    size_t rendered = 0;
    for (const auto& [cat, names] : mHeritageGroups) {
        char treeLabel[128];
        std::snprintf(treeLabel, sizeof(treeLabel), "%s (%zu)", cat.c_str(), names.size());
        if (ImGui::TreeNode(treeLabel)) {
            for (const auto& name : names) {
                const auto found = mf.getEntries().find(name);
                if (found == mf.getEntries().end()) continue;
                const auto* e = &found->second;
                ImGui::Selectable(e->name.c_str());
                ++rendered;

                // Drag source — payload = logical name.
                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
                    ImGui::SetDragDropPayload("HERITAGE_TEXTURE",
                                              e->name.c_str(),
                                              e->name.size() + 1);
                    ImGui::Text("Heritage: %s", e->name.c_str());
                    ImGui::EndDragDropSource();
                }

                // Hover tooltip with metadata (and thumbnail if cache + texture loaded).
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("%s", e->name.c_str());
                    if (!e->license.empty()) {
                        ImGui::TextDisabled("license: %s", e->license.c_str());
                    }
                    if (!e->author.empty()) {
                        ImGui::TextDisabled("author : %s", e->author.c_str());
                    }
                    if (e->size_bytes > 0) {
                        ImGui::TextDisabled("size   : %.1f KB",
                                            (double)e->size_bytes / 1024.0);
                    }
                    if (mThumbCache && !e->filename.empty()) {
                        // Best-effort thumbnail — skip silently if not yet loaded.
                        std::string fn = mf.resolveAndLoad(e->name);
                        if (!fn.empty()) {
                            ImTextureID tid = mThumbCache->getThumbnail(fn);
                            if (tid) {
                                ImGui::Image(tid, ImVec2(96, 96));
                            }
                        }
                    }
                    ImGui::EndTooltip();
                }
            }
            ImGui::TreePop();
        }
    }
    mHeritageRenderedCount = rendered;
}

// ── Toolbar ──────────────────────────────────────────────────────────────

void AssetBrowserPanel::renderToolbar() {
    // Search bar
    ImGui::SetNextItemWidth(-120.0f);
    if (ImGui::InputTextWithHint("##ABSearch", "Search assets...", mSearchBuf, sizeof(mSearchBuf))) {
        applyFilters();
    }

    ImGui::SameLine();

    // Grid/List toggle
    if (ImGui::Button(mGridView ? "List" : "Grid")) {
        mGridView = !mGridView;
    }

    ImGui::SameLine();

    // Refresh
    if (ImGui::Button("Refresh")) {
        ResourceEnumerator::invalidateCache();
        mNeedsRefresh = true;
    }
}

// ── Grid view ────────────────────────────────────────────────────────────

/// Les favoris, un trait, puis le reste ; seules les lignes visibles sont dessinées.
void AssetBrowserPanel::renderRows(int columns, const std::function<void(const AssetInfo&, bool)>& item) {
    const auto rows = [&](std::size_t first, std::size_t count) {
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>((count + columns - 1) / columns));
        while (clipper.Step())
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
                for (int column = 0; column < columns; ++column) {
                    const auto place = first + static_cast<std::size_t>(row) * columns + column;
                    if (place >= first + count || place >= mFilteredAssets.size()) break;
                    if (column > 0) ImGui::SameLine();
                    item(*mFilteredAssets[place], first == 0 && place < mShownFavorites);
                }
    };
    const std::size_t favorites = mShownFavorites, all = mFilteredAssets.size();
    if (favorites > 0) {
        rows(0, favorites);
        ImGui::Separator();
        ImGui::TextDisabled("All Assets");
        ImGui::Separator();
    }
    rows(favorites, all - favorites);
}

void AssetBrowserPanel::renderGrid() {
    constexpr float thumbSize = 64.0f;
    const int columns = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / (thumbSize + 16.0f)));

    ImGui::BeginChild("##ABGridScroll", {0, 0}, ImGuiChildFlags_None, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    renderRows(columns, [&](const AssetInfo& asset, bool fav) {
        const auto* a = &asset;
        ImGui::BeginGroup();
        {
            // Thumbnail placeholder (colored rect based on type)
            ImVec4 col = {0.3f, 0.3f, 0.3f, 1.0f};
            if (a->type == "Mesh")     col = {0.2f, 0.5f, 0.8f, 1.0f};
            if (a->type == "Texture")  col = {0.8f, 0.6f, 0.2f, 1.0f};
            if (a->type == "Material") col = {0.6f, 0.3f, 0.7f, 1.0f};
            if (a->type == "Shader")   col = {0.2f, 0.8f, 0.4f, 1.0f};
            if (a->type == "Particle") col = {0.9f, 0.4f, 0.3f, 1.0f};
            if (a->type == "Effect")   col = {0.5f, 0.7f, 0.9f, 1.0f};
            if (a->type == "Video")    col = {0.8f, 0.3f, 0.5f, 1.0f};
            if (a->type == "Preset")   col = {0.9f, 0.8f, 0.2f, 1.0f};
            if (a->type == "Template") col = {0.4f, 0.8f, 0.8f, 1.0f};

            ImVec2 pos = ImGui::GetCursorScreenPos();

            // For textures, try to show actual thumbnail
            if (a->type == "Texture" && mThumbCache) {
                ImTextureID tid = mThumbCache->getThumbnail(a->name);
                if (tid) {
                    ImGui::Image(tid, {thumbSize, thumbSize});
                } else {
                    ImGui::GetWindowDrawList()->AddRectFilled(pos, {pos.x + thumbSize, pos.y + thumbSize},
                        ImGui::ColorConvertFloat4ToU32(col), 4.0f);
                    ImGui::Dummy({thumbSize, thumbSize});
                }
            } else {
                ImGui::GetWindowDrawList()->AddRectFilled(pos, {pos.x + thumbSize, pos.y + thumbSize},
                    ImGui::ColorConvertFloat4ToU32(col), 4.0f);
                // Type label centered in the rect
                const char* typeShort = a->type.c_str();
                ImVec2 textSize = ImGui::CalcTextSize(typeShort);
                ImGui::GetWindowDrawList()->AddText(
                    {pos.x + (thumbSize - textSize.x) * 0.5f, pos.y + (thumbSize - textSize.y) * 0.5f},
                    IM_COL32(255, 255, 255, 200), typeShort);
                ImGui::Dummy({thumbSize, thumbSize});
            }

            // Invisible button for interaction
            ImGui::SetCursorScreenPos(pos);
            char btnId[256];
            std::snprintf(btnId, sizeof(btnId), "##ab_%s_%s", a->type.c_str(), a->name.c_str());
            ImGui::InvisibleButton(btnId, {thumbSize, thumbSize});

            // Double-click → create node
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                if (mDropCallback) mDropCallback(a->type, a->name);
            }

            // Drag source
            beginDragDrop(*a);

            // Tooltip
            if (ImGui::IsItemHovered()) renderTooltip(*a);

            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                renderContextMenu(*a);
                ImGui::EndPopup();
            }

            // Favorite star
            if (fav) {
                ImGui::GetWindowDrawList()->AddText(
                    {pos.x + thumbSize - 14, pos.y + 2}, IM_COL32(255, 215, 0, 255), "*");
            }

            ImGui::TextUnformatted(fitText(a->label(), thumbSize).c_str());
        }
        ImGui::EndGroup();
    });

    ImGui::EndChild();
}

// ── List view ────────────────────────────────────────────────────────────

void AssetBrowserPanel::renderList() {
    ImGui::BeginChild("##ABListScroll", {0, 0}, ImGuiChildFlags_None, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    renderRows(1, [&](const AssetInfo& asset, bool fav) {
        const auto* a = &asset;
        // Row: [type] name - description
        char rowText[512];
        std::snprintf(rowText, sizeof(rowText), "[%s] %s - %s%s",
                      a->type.c_str(), a->label().c_str(), a->description.c_str(),
                      fav ? " *" : "");

        ImGui::Selectable(rowText, false, ImGuiSelectableFlags_AllowDoubleClick);

        // Double-click → create node
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            if (mDropCallback) mDropCallback(a->type, a->name);
        }

        // Drag source
        beginDragDrop(*a);

        // Tooltip
        if (ImGui::IsItemHovered()) renderTooltip(*a);

        // Context menu
        if (ImGui::BeginPopupContextItem()) {
            renderContextMenu(*a);
            ImGui::EndPopup();
        }
    });

    ImGui::EndChild();
}

// ── Tooltip ──────────────────────────────────────────────────────────────

void AssetBrowserPanel::renderTooltip(const AssetInfo& a) {
    ImGui::BeginTooltip();
    ImGui::Text("Name: %s", a.name.c_str());
    ImGui::Text("Type: %s", a.type.c_str());
    ImGui::Text("Description: %s", a.description.c_str());

    if (a.vertexCount > 0)
        ImGui::Text("Vertices: %d | Triangles: %d", a.vertexCount, a.triangleCount);
    if (a.nodeCount > 0)
        ImGui::Text("Nodes in graph: %d", a.nodeCount);

    if (!a.tags.empty()) {
        ImGui::Text("Tags:");
        ImGui::SameLine();
        for (size_t i = 0; i < a.tags.size(); ++i) {
            if (i > 0) ImGui::SameLine();
            ImGui::TextColored({0.6f, 0.8f, 1.0f, 1.0f}, "%s", a.tags[i].c_str());
        }
    }
    ImGui::EndTooltip();
}

// ── Context menu ─────────────────────────────────────────────────────────

void AssetBrowserPanel::renderContextMenu(const AssetInfo& a) {
    if (mDropCallback && ImGui::MenuItem(a.type == "Template" ? "Open" : "Add to Scene")) mDropCallback(a.type, a.name);
    if (a.type == "Material" && mEditMaterial && ImGui::MenuItem("Edit Material")) mEditMaterial(a.name);
    if (isFavorite(a)) {
        if (ImGui::MenuItem("Remove from Favorites")) {
            const_cast<AssetBrowserPanel*>(this)->toggleFavorite(a);
        }
    } else {
        if (ImGui::MenuItem("Add to Favorites")) {
            const_cast<AssetBrowserPanel*>(this)->toggleFavorite(a);
        }
    }
}

// ── Drag & drop ──────────────────────────────────────────────────────────

void AssetBrowserPanel::beginDragDrop(const AssetInfo& a) {
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
        // Use the same payload type names as PresetBrowserPanel / InspectorPanel
        // so ViewportPanel and NodeEditorPanel accept them.
        const char* payloadType = "ASSET_GENERIC";
        if (a.type == "Mesh")     payloadType = "MESH_NAME";
        if (a.type == "Texture")  payloadType = "TEXTURE_NAME";
        if (a.type == "Shader")   payloadType = "SHADER_NAME";
        if (a.type == "Particle") payloadType = "PARTICLE_NAME";
        if (a.type == "Material") payloadType = "MATERIAL_NAME";
        if (a.type == "Video")    payloadType = "VIDEO_NAME";
        if (a.type == "Preset")   payloadType = "PRESET_NAME";
        if (a.type == "Effect")   payloadType = "COMPOSITOR_NAME";
        if (a.type == "Template") payloadType = "TEMPLATE_NAME";
        ImGui::SetDragDropPayload(payloadType, a.name.c_str(), a.name.size() + 1);
        ImGui::Text("%s: %s", a.type.c_str(), a.name.c_str());
        ImGui::EndDragDropSource();
    }
}

} // namespace bbfx
