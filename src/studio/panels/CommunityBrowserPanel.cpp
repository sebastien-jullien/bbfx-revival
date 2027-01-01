#include "CommunityBrowserPanel.h"
#include "../assistant/Pointer.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../../core/Version.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include <imgui.h>

#include "../OpenExternal.h"
#include "../../plugin/CommunityIndex.h"
#include "../../plugin/GithubReactionsFetcher.h"
#include "../../plugin/PluginManager.h"
#include "../../plugin/PluginManifest.h"
#include "../../network/HttpClient.h"
#include "../MarkdownRenderer.h"
#include "../ToastSystem.h"
#include "../dialogs/PermissionPromptDialog.h"
#include "../dialogs/PluginInstall.h"

namespace bbfx {

namespace {

const char* kSortLabels[] = {
    trLater("Trending"), trLater("Most Installed"), trLater("Recently Updated"),
    trLater("Top Rated"), trLater("Name")
};

const char* kLicenseOptions[] = {
    "MIT", "Apache-2.0", "GPL-3.0", "BSD-3-Clause", "CC0-1.0", "Proprietary"
};

const char* kCategoryOptions[] = {
    trLater("Geometry"), trLater("Color"), trLater("PostProcess"), trLater("Particle"), trLater("Camera"),
    trLater("Audio"), trLater("Scene"), trLater("Gamepad"), trLater("Custom"),
    trLater("OutputTemplate"), trLater("ScenePreset")
};

std::string formatInstalls(int n) {
    char buf[32];
    if (n < 1000) return trCounted(n, "%d install", "%d installs");
    if (n < 1'000'000) std::snprintf(buf, sizeof(buf), tr("%.1fk installs"), n / 1000.0);
    else                    std::snprintf(buf, sizeof(buf), tr("%.1fM installs"), n / 1'000'000.0);
    return buf;
}

std::string starsString(float rating) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%.1f/5", static_cast<double>(rating));
    return buf;
}

} // anonymous

CommunityBrowserPanel::CommunityBrowserPanel() = default;

void CommunityBrowserPanel::focusOnEntry(const std::string& id) {
    ensureLoaded();
    if (mLoading) {             // la liste arrive : le plugin y sera cherché
        mWaiting = id;
        return;
    }
    if (CommunityIndex::instance().findById(id)) {
        mSelectedId = id;
    } else {
        ToastSystem::instance().toast(trWith("Plugin '{}' not in community index", id),
                                      ToastSeverity::Warning, 4.0f);
        mSelectedId.clear();
    }
}

void CommunityBrowserPanel::ensureLoaded() {
    auto& index = CommunityIndex::instance();
    if (mLoading || (!mRefreshPending && (index.isLoaded() || mFailed))) return;
    const bool forced = std::exchange(mForced, false);
    mRefreshPending = false;
    mFailed = false;
    mLoading = true;
    ToastSystem::instance().toast(tr("Loading community index..."),
                                    ToastSeverity::Info, 2.0f);
    const auto done = [this](bool ok) {
        mLoading = false;
        mFailed = !ok;
        if (!ok) {
            mWaiting.clear();
            ToastSystem::instance().toast(
                trWith("Community index load failed: {}", CommunityIndex::instance().lastError()),
                ToastSeverity::Error, 6.0f);
            return;
        }

        ToastSystem::instance().toast(
            trWith("Community index loaded ({} plugins)", CommunityIndex::instance().size()),
            ToastSeverity::Info, 3.0f);
        if (!mWaiting.empty()) focusOnEntry(std::exchange(mWaiting, {}));
    };
    if (forced) index.refresh(done);
    else index.loadOrRefresh(done);
}

void CommunityBrowserPanel::render(bool* open) {
    if (!open || !*open) return;

    ImGui::SetNextWindowSize({ 1100, 620 }, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(trLabel("Community Browser##v35"), open)) {
        ImGui::End();
        return;
    }

    ensureLoaded();

    // Layout: sidebar | grid | details (collapsible)
    const float sidebarW = std::max(240.0f, wideEnough(trLabel("Author / Rating / Version"), 0.0f) + 2.0f * ImGui::GetTreeNodeToLabelSpacing() + ImGui::GetStyle().ScrollbarSize);
    const float detailsW = 380.0f;
    const float spacing  = 8.0f;
    const float available = ImGui::GetContentRegionAvail().x;
    const bool narrow = available < sidebarW + detailsW + 200.0f + 2.0f * spacing;      // la fiche passe sous la liste
    const float gridW = narrow ? 0.0f : available - sidebarW - detailsW - 2.0f * spacing;

    ImGui::BeginChild("##cb_sidebar", { sidebarW, 0 }, true);
    renderSidebar();
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::BeginChild("##cb_grid", { gridW, narrow && !mSelectedId.empty() ? ImGui::GetContentRegionAvail().y * 0.5f : 0.0f }, true);
    renderGrid();
    ImGui::EndChild();
    if (!narrow) ImGui::SameLine();
    if (!narrow || !mSelectedId.empty()) {
        ImGui::BeginChild("##cb_details", { 0, 0 }, true);
        renderDetails(detailsW);
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    ImGui::End();
}

void CommunityBrowserPanel::renderSidebar() {
    ImGui::TextDisabled(tr("Search & Filters"));
    ImGui::Separator();

    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s", mSearch.c_str());
    ImGui::SetNextItemWidth(-1);
    if (ImGui::InputTextWithHint("##cb_search", tr("Search..."), buf, sizeof(buf))) {
        mSearch = buf;
    }

    // Sort
    ImGui::SetNextItemWidth(-1);
    assistant::nameItem("##cb_sort", {kSortLabels[mSortMode]});
    ImGui::Combo("##cb_sort", &mSortMode, [](void* labels, int i) { return tr(static_cast<const char**>(labels)[i]); }, kSortLabels, IM_ARRAYSIZE(kSortLabels));

    ImGui::Checkbox(trLabel("Featured only"), &mShowFeaturedOnly);

    ImGui::Spacing();
    if (ImGui::CollapsingHeader(trLabel("Categories"), ImGuiTreeNodeFlags_DefaultOpen)) {
        for (const auto* c : kCategoryOptions) {
            bool on = std::find(mCategories.begin(), mCategories.end(), c) != mCategories.end();
            if (ImGui::Checkbox(trLabel(c), &on)) {
                if (on) mCategories.push_back(c);
                else    mCategories.erase(std::remove(mCategories.begin(),
                                                      mCategories.end(), c),
                                          mCategories.end());
            }
        }
    }

    if (ImGui::CollapsingHeader(trLabel("License"))) {
        for (const auto* l : kLicenseOptions) {
            bool on = std::find(mLicenses.begin(), mLicenses.end(), l) != mLicenses.end();
            if (ImGui::Checkbox(l, &on)) {
                if (on) mLicenses.push_back(l);
                else    mLicenses.erase(std::remove(mLicenses.begin(),
                                                     mLicenses.end(), l),
                                        mLicenses.end());
            }
        }
    }

    if (ImGui::CollapsingHeader(trLabel("Author / Rating / Version"))) {
        char authBuf[128];
        std::snprintf(authBuf, sizeof(authBuf), "%s", mAuthor.c_str());
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputTextWithHint("##cb_author", tr("Author (contains)"),
                                     authBuf, sizeof(authBuf))) {
            mAuthor = authBuf;
        }
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##cb_minrating", &mMinRating, 0.0f, 5.0f,
                            tr("Min rating: %.1f"));
        ImGui::Checkbox(trLabel("Works with this BBFx"), &mOnlyFitting);
    }

    ImGui::Spacing();
    if (ImGui::Button(trLabel("Refresh"), {-1, 0})) {
        requestRefresh(true);
        mReadmeByEntry.clear();
    }
    ImGui::TextDisabled("%s", trCounted(static_cast<long long>(CommunityIndex::instance().size()), "%d plugin in index", "%d plugins in index").c_str());
}

void CommunityBrowserPanel::renderGrid() {
    if (!CommunityIndex::instance().isLoaded()) {
        quietText(tr("Community index is loading or could not be fetched."));
        if (!CommunityIndex::instance().lastError().empty()) {
            ImGui::TextColored({1.0f, 0.5f, 0.5f, 1.0f}, "%s",
                                CommunityIndex::instance().lastError().c_str());
        }
        return;
    }

    CommunityIndex::Filter f;
    f.search          = mSearch;
    f.categories      = mCategories;
    f.licenses        = mLicenses;
    f.author          = mAuthor;
    f.minRating       = mMinRating;
    if (mOnlyFitting) f.worksWith = BBFX_VERSION_STRING;
    f.sortMode        = mSortMode;

    auto entries = CommunityIndex::instance().filtered(f);
    if (mShowFeaturedOnly) {
        entries.erase(std::remove_if(entries.begin(), entries.end(),
            [](const CommunityIndexEntry* e) { return !e->featured; }),
            entries.end());
    }

    // Featured section (top) — shown when not already filtered to featured.
    if (!mShowFeaturedOnly) {
        std::vector<const CommunityIndexEntry*> featured;
        for (const auto* e : entries) if (e->featured) featured.push_back(e);
        if (!featured.empty()) {
            ImGui::TextColored({1.0f, 0.85f, 0.35f, 1.0f}, tr("* Featured"));
            ImGui::Separator();
            ImGui::PushID("featured");              // les mêmes plugins reviennent dans la liste
            for (const auto* e : featured) renderCard(*e);
            ImGui::PopID();
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
        }
    }

    if (entries.empty()) {
        quietText(tr("(no plugins match the current filters)"));
        return;
    }
    for (const auto* e : entries) renderCard(*e);
}

void CommunityBrowserPanel::renderCard(const CommunityIndexEntry& e) {
    ImGui::PushID(e.id.c_str());
    bool selected = (mSelectedId == e.id);

    const float line = ImGui::GetTextLineHeightWithSpacing();       // la carte suit la taille du texte
    const ImVec2 padding{8, 6};
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, padding);
    if (ImGui::Selectable(("##cb_sel_" + e.id).c_str(), selected,
                           ImGuiSelectableFlags_AllowDoubleClick | ImGuiSelectableFlags_AllowOverlap,
                           {0, 3.0f * line + 8.0f})) {
        mSelectedId = e.id;
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            startInstall(e);
        }
    }
    ImGui::PopStyleVar();

    // Draw the contents overlayed on top of the Selectable.
    auto* dl = ImGui::GetWindowDrawList();
    ImVec2 p0 = ImGui::GetItemRectMin();
    ImVec2 p1 = ImGui::GetItemRectMax();

    ImGui::SetCursorScreenPos({p0.x + 8, p0.y + 4});
    ImGui::TextUnformatted(e.name.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("v%s", e.version.c_str());
    if (e.featured) {
        ImGui::SameLine();
        ImGui::TextColored({1.0f, 0.85f, 0.35f, 1.0f}, tr("[Featured]"));
    }

    ImGui::SetCursorScreenPos({p0.x + 8, p0.y + 4 + line});
    ImGui::TextDisabled(tr("by %s"), e.author.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("(%s)", tr(e.category.c_str()));

    ImGui::SetCursorScreenPos({p0.x + 8, p0.y + 4 + 2 * line});
    if (e.rating > 0) {
        ImGui::TextColored({1.0f, 0.85f, 0.35f, 1.0f}, "%s", starsString(e.rating).c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("(%d)", e.ratingCount);
        ImGui::SameLine();
    }
    ImGui::TextDisabled("%s", formatInstalls(e.installs).c_str());

    // Quick install icon on the right (small ▼ — plain text "Install")
    const float btnW = wideEnough(trLabel("Install"), 80.0f);
    ImGui::SetCursorScreenPos({p1.x - btnW - 6, p0.y + 4 + line});
    if (ImGui::SmallButton(trLabel("Install##" + e.id).c_str())) {
        startInstall(e);
    }

    (void)dl;
    ImGui::PopID();
}

void CommunityBrowserPanel::renderDetails(float /*detailWidth*/) {
    if (mSelectedId.empty()) {
        quietText(tr("Select a plugin on the left to see its details."));
        ImGui::Spacing();
        quietText(tr("Tip: Double-click a card to install it directly."));
        return;
    }
    const auto* e = CommunityIndex::instance().findById(mSelectedId);
    if (!e) {
        quietText(tr("(selection out of sync - pick another plugin)"));
        return;
    }

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::Text("%s", e->name.c_str());
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::TextDisabled("v%s", e->version.c_str());
    if (e->featured) {
        ImGui::SameLine();
        ImGui::TextColored({1.0f, 0.85f, 0.35f, 1.0f}, tr("[Featured]"));
    }

    // Author name is clickable (Lot I): forwards to the AuthorProfilePanel
    // via the mOnOpenAuthor hook wired by StudioApp.
    if (mOnOpenAuthor) {
        ImGui::TextDisabled(tr("by"));
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.75f, 1.0f, 1.0f));
        ImGui::TextUnformatted(e->author.c_str());
        ImGui::PopStyleColor();
        if (ImGui::IsItemClicked()) mOnOpenAuthor(e->author);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Show all plugins from %s"),
                                                       e->author.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("-  %s  -  %s",
                             e->license.c_str(),
                             tr(e->category.c_str()));
    } else {
        ImGui::TextDisabled(tr("by %s  -  %s  -  %s"),
                             e->author.c_str(),
                             e->license.c_str(),
                             tr(e->category.c_str()));
    }

    // v3.5 Lot I — request the live rating from GitHub Reactions when the
    // details pane opens a plugin that has a `githubIssue` wired. The
    // call is cached (1h TTL) so leaving and returning to the same entry
    // doesn't re-hit the API.
    if (e->githubIssue > 0 && !e->liveRatingValid && GithubReactionsFetcher::instance().shouldAsk(e->githubIssue)) {
        int issue = e->githubIssue;
        std::string id = e->id;
        GithubReactionsFetcher::instance().fetch(issue,
            [id](GithubReactionsFetcher::Result r) {
                auto* me = CommunityIndex::instance().findById(id);
                if (!me || !r.valid) return;
                me->liveRating      = r.rating;
                me->liveRatingCount = r.thumbsUp + r.thumbsDown;
                me->liveRatingValid = true;
            });
    }

    ImGui::Spacing();

    float displayRating = e->liveRatingValid ? e->liveRating : e->rating;
    int   displayCount  = e->liveRatingValid ? e->liveRatingCount : e->ratingCount;
    if (displayRating > 0) {
        ImGui::TextColored({1.0f, 0.85f, 0.35f, 1.0f}, "%s", starsString(displayRating).c_str());
        ImGui::SameLine();
        if (e->liveRatingValid) {
            ImGui::TextDisabled(tr("(%d live)"), displayCount);
        } else {
            ImGui::TextDisabled(tr("(%d ratings)"), displayCount);
        }
        ImGui::SameLine();
    }
    ImGui::TextDisabled("%s", formatInstalls(e->installs).c_str());

    if (!e->description.empty()) {
        ImGui::Spacing();
        ImGui::TextWrapped("%s", e->description.c_str());
    }

    if (!e->permissions.empty()) {
        ImGui::Spacing();
        ImGui::TextDisabled(tr("Permissions:"));
        for (auto p : e->permissions) {
            const auto& d = describePermission(p);
            ImGui::BulletText("%s  %s", d.icon, tr(d.label));
            ImGui::Indent();
            ImGui::TextDisabled("%s", tr(d.description));
            ImGui::Unindent();
        }
    } else {
        ImGui::Spacing();
        quietText(tr("No special permissions requested."));
    }

    ImGui::Spacing();
    ImGui::Separator();

    // Action buttons
    if (wideButton(trLabel("Install"), 140.0f)) startInstall(*e);
    ImGui::SameLine();
    ImGui::BeginDisabled(e->homepage.empty());
    if (wideButton(trLabel("Homepage"), 120.0f)) openLink(e->homepage);
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (wideButton(trLabel("Report"), 80.0f)) {
        std::string reportUrl = e->homepage;
        if (reportUrl.empty()) reportUrl = "https://github.com/bonneballefx/bbfx-community-plugins/issues";
        openLink(reportUrl);
    }

    ImGui::Spacing();
    if (ImGui::BeginTabBar("##cb_details_tabs")) {
        if (ImGui::BeginTabItem(trLabel("README"))) {
            const auto [it, fresh] = mReadmeByEntry.try_emplace(e->id);
            if (fresh && e->readmeUrl.empty()) it->second = {true, tr("(no README URL provided by index entry)")};
            else if (fresh)
                HttpClient::instance().get(e->readmeUrl, [this, id = e->id](const HttpResponse& r) {
                    const auto why = r.error.empty() ? "HTTP " + std::to_string(r.status) : r.error;
                    mReadmeByEntry[id] = {true, r.status == 200 && r.error.empty() ? r.body : trWith("(README fetch failed: {})", why)};
                });
            if (!it->second.here) ImGui::TextDisabled(tr("Loading README..."));
            else if (it->second.text.empty()) quietText(tr("(this README is empty)"));
            else MarkdownRenderer::draw(it->second.text);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(trLabel("Details"))) {
            ImGui::BulletText(tr("id: %s"), e->id.c_str());
            ImGui::BulletText(tr("size: %llu bytes"), static_cast<unsigned long long>(e->size));
            ImGui::BulletText(tr("sha256: %s"), e->sha256.empty() ? tr("(not set)") : e->sha256.c_str());
            ImGui::BulletText(tr("updated: %s"), e->updatedAt.c_str());
            ImGui::BulletText(tr("bbfx_version: %s"), e->bbfxVersion.c_str());
            if (!e->tags.empty()) {
                ImGui::BulletText(tr("tags:"));
                for (const auto& t : e->tags) { ImGui::SameLine(); ImGui::TextDisabled("[%s]", t.c_str()); }
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void CommunityBrowserPanel::startInstall(const CommunityIndexEntry& e) { PluginInstall::fromCatalog(e); }

} // namespace bbfx
