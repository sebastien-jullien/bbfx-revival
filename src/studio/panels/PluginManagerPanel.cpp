#include "PluginManagerPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <memory>
#include <regex>

#include <imgui.h>

#include "../OpenExternal.h"
#include "../../plugin/PluginManager.h"
#include "../../plugin/PluginRegistry.h"
#include "../../plugin/PluginErrorLog.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../commands/PluginCommands.h"
#include "../dialogs/PluginInstall.h"

namespace bbfx {

namespace {

// Lowercase helper for case-insensitive search.
std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Taille d'un dossier, en octets. Ce qui ne se lit pas compte pour rien.
uint64_t dirSize(const std::filesystem::path& p) {
    uint64_t total = 0;
    std::error_code ec;
    for (std::filesystem::recursive_directory_iterator it(p, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code unread;
        if (!it->is_regular_file(unread)) continue;
        if (const auto size = it->file_size(unread); !unread) total += size;
    }
    return total;
}

std::string humanSize(uint64_t bytes) {
    char buf[32];
    if (bytes < 1024)            std::snprintf(buf, sizeof(buf), tr("%llu B"),  static_cast<unsigned long long>(bytes));
    else if (bytes < 1024*1024)  std::snprintf(buf, sizeof(buf), tr("%.1f KB"), bytes / 1024.0);
    else if (bytes < 1024ull*1024*1024) std::snprintf(buf, sizeof(buf), tr("%.1f MB"), bytes / (1024.0 * 1024));
    else std::snprintf(buf, sizeof(buf), tr("%.2f GB"), bytes / (1024.0 * 1024 * 1024));
    return buf;
}

const ImVec4& badgeColor(PluginState s) {
    static const ImVec4 kGreen   {0.40f, 0.90f, 0.50f, 1.0f};
    static const ImVec4 kGray    {0.60f, 0.60f, 0.60f, 1.0f};
    static const ImVec4 kRed     {0.95f, 0.45f, 0.45f, 1.0f};
    static const ImVec4 kBlue    {0.55f, 0.75f, 1.00f, 1.0f};
    static const ImVec4 kYellow  {0.95f, 0.85f, 0.30f, 1.0f};
    switch (s) {
        case PluginState::ENABLED:    return kGreen;
        case PluginState::DISABLED:
        case PluginState::UNLOADED:   return kGray;
        case PluginState::FAILED:     return kRed;
        case PluginState::LOADED:     return kBlue;
        case PluginState::VALIDATED:
        case PluginState::DISCOVERED: return kYellow;
    }
    return kGray;
}

bool matchesSearch(const PluginInfo& p, const std::string& query, bool regex) {
    if (query.empty()) return true;
    if (!regex) {
        std::string needle = toLower(query);
        if (toLower(p.manifest.name).find(needle) != std::string::npos) return true;
        if (toLower(p.id).find(needle) != std::string::npos) return true;
        if (toLower(p.manifest.description).find(needle) != std::string::npos) return true;
        for (const auto& tag : p.manifest.tags)
            if (toLower(tag).find(needle) != std::string::npos) return true;
        return false;
    }
    try {
        std::regex r(query, std::regex::icase);
        if (std::regex_search(p.manifest.name, r)) return true;
        if (std::regex_search(p.id, r)) return true;
        if (std::regex_search(p.manifest.description, r)) return true;
        for (const auto& tag : p.manifest.tags)
            if (std::regex_search(tag, r)) return true;
    } catch (const std::exception&) {
        return false; // malformed regex — treat as no match
    }
    return false;
}

} // anonymous

uint64_t PluginManagerPanel::sizeOf(const PluginInfo& plugin) {
    const auto [known, isNew] = mSizes.try_emplace(plugin.id);
    auto& [read, size] = known->second;
    if (isNew || read != plugin.installedAt) {
        size = dirSize(plugin.directoryPath);
        read = plugin.installedAt;
    }
    return size;
}

void PluginManagerPanel::render(bool* open) {
    if (!open || !*open) return;

    ImGui::SetNextWindowSize({ 720, 480 }, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(trLabel("Plugin Manager##v35"), open)) {
        ImGui::End();
        return;
    }

    if (ImGui::IsWindowAppearing()) mSizes.clear();         // un plugin peut écrire dans son dossier
    if (ImGui::BeginTabBar("##pmgrTabs")) {
        if (ImGui::BeginTabItem(trLabel("Installed"))) {
            mActiveTab = 0;
            renderInstalledTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(trLabel("Community"))) {
            mActiveTab = 1;
            renderCommunityTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

void PluginManagerPanel::renderInstalledTab() {
    auto& pm = PluginManager::instance();
    auto ids = pm.listPlugins();

    // ── Toolbar : search + sort + bulk actions ────────────────────────────
    ImGui::SetNextItemWidth(wideEnough(tr("Search (name/id/tags)"), 260.0f));
    ImGui::InputTextWithHint("##pmgr_search", tr("Search (name/id/tags)"),
                             mSearchBuf, sizeof(mSearchBuf));
    ImGui::SameLine();
    ImGui::Checkbox(trLabel("regex"), &mUseRegex);
    sameLineIfFits(140.0f + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(tr("Sort")).x);

    const char* kSortLabels[] = { trLabel("Name"), trLabel("Installed"), trLabel("Size") };
    ImGui::SetNextItemWidth(140.0f);
    ImGui::Combo(trLabel("Sort"), &mSortMode, kSortLabels, IM_ARRAYSIZE(kSortLabels));

    sameLineIfFits(wideEnough(tr("Enable all"), 0.0f) + wideEnough(tr("Disable all"), 0.0f) + ImGui::GetStyle().ItemSpacing.x);
    if (ImGui::SmallButton(trLabel("Enable all"))) {
        auto all = std::make_unique<CompoundCommand>(tr("Enable all plugins"));
        std::vector<std::string> asked;
        for (const auto& id : ids)
            if (const auto* p = pm.getPlugin(id); p && p->state != PluginState::ENABLED && !p->isBuiltin) {
                all->add(std::make_unique<PluginEnableCommand>(id, /*restored=*/true));
                asked.push_back(id);
            }
        if (!asked.empty()) CommandManager::instance().execute(std::move(all));
        std::string failed;
        for (const auto& id : asked)
            if (const auto* p = pm.getPlugin(id); !p || p->state != PluginState::ENABLED) failed += (failed.empty() ? "" : ", ") + id;
        if (failed.empty()) ToastSystem::instance().toast(trCounted(static_cast<long long>(asked.size()), "%d plugin enabled", "%d plugins enabled"), ToastSeverity::Info, 2.5f);
        else ToastSystem::instance().toast(trWith("Not enabled: {}", failed), ToastSeverity::Error, 8.0f);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton(trLabel("Disable all"))) {
        auto all = std::make_unique<CompoundCommand>(tr("Disable all plugins"));
        for (const auto& id : ids)
            if (const auto* p = pm.getPlugin(id); p && p->state == PluginState::ENABLED) all->add(std::make_unique<PluginDisableCommand>(id));
        if (!all->empty()) CommandManager::instance().execute(std::move(all));
        ToastSystem::instance().toast(tr("Disabled all plugins"), ToastSeverity::Info, 2.5f);
    }

    ImGui::Separator();

    // ── Filter + sort ─────────────────────────────────────────────────────
    struct Row {
        std::string id;
        const PluginInfo* p = nullptr;
        uint64_t sizeBytes = 0;
    };
    std::vector<Row> rows;
    std::string q(mSearchBuf);
    uint64_t totalSize = 0;
    for (const auto& id : ids) {
        const auto* p = pm.getPlugin(id);
        if (!p) continue;
        if (!matchesSearch(*p, q, mUseRegex)) continue;
        Row r;
        r.id = id;
        r.p = p;
        r.sizeBytes = sizeOf(*p);
        totalSize += r.sizeBytes;
        rows.push_back(std::move(r));
    }

    auto cmp = [this](const Row& a, const Row& b) {
        switch (mSortMode) {
            case 1: return a.p->installedAt > b.p->installedAt;
            case 2: return a.sizeBytes      > b.sizeBytes;
            default: return a.p->manifest.name < b.p->manifest.name;
        }
    };
    std::sort(rows.begin(), rows.end(), cmp);

    if (rows.empty()) {
        bool readable = true;
        if (mUseRegex) {
            try {
                [[maybe_unused]] const std::regex tried(q, std::regex::icase);
            } catch (const std::regex_error&) {
                readable = false;
            }
        }
        ImGui::TextDisabled("%s", readable ? tr("No plugins match the current filter.") : tr("This expression cannot be read."));
    }

    // ── Rows ──────────────────────────────────────────────────────────────
    ImGui::BeginChild("##pmgr_list", {0, -ImGui::GetFrameHeightWithSpacing() * 1.5f});
    for (const auto& row : rows) {
        const auto* p = row.p;
        bool enabled = p->state == PluginState::ENABLED;
        ImGui::PushID(p->id.c_str());

        // Cocher un plugin en erreur le relit et le réessaie.
        if (ImGui::Checkbox("##enabled", &enabled)) {
            PluginInstall::later([id = p->id, enabled] {
                if (!enabled) return CommandManager::instance().execute(std::make_unique<PluginDisableCommand>(id));
                CommandManager::instance().execute(std::make_unique<PluginEnableCommand>(id));
                if (const auto* now = PluginManager::instance().getPlugin(id); now && now->state != PluginState::ENABLED)
                    ToastSystem::instance().toast(id + ": " + now->lastError, ToastSeverity::Error, 6.0f);
            });
        }
        ImGui::SameLine();

        // Name + version + state badge.
        ImGui::TextColored(badgeColor(p->state), "%s", tr(toString(p->state)));
        ImGui::SameLine();
        ImGui::Text("%s", p->manifest.name.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("v%s", p->manifest.version.c_str());
        if (p->isBuiltin) {
            ImGui::SameLine();
            ImGui::TextColored({0.55f, 0.75f, 1.0f, 1.0f}, tr("[builtin]"));
        }
        ImGui::SameLine(0.0f, 20.0f);
        ImGui::TextDisabled("%s", humanSize(row.sizeBytes).c_str());

        // Error badge + tooltip
        if (!p->lastError.empty()) {
            ImGui::SameLine();
            ImGui::TextColored({1.0f, 0.4f, 0.4f, 1.0f}, tr("[error]"));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", p->lastError.c_str());
        }

        // Inline actions dropdown (... button)
        ImGui::SameLine(ImGui::GetContentRegionAvail().x + ImGui::GetCursorPosX() - 28.0f);
        if (ImGui::SmallButton("...")) ImGui::OpenPopup("action_menu");
        if (ImGui::BeginPopup("action_menu")) {
            if (ImGui::MenuItem(trLabel("Open folder"))) {
                openFolder(p->directoryPath);
            }
            if (!p->manifest.homepage.empty()) {
                if (ImGui::MenuItem(trLabel("Homepage"))) openLink(p->manifest.homepage);
            }
            // Relit le plugin sur le disque ; un plugin actif, ou arrêté par une erreur, repart.
            if (ImGui::MenuItem(trLabel("Reload"))) PluginManager::instance().reload(p->id);
            ImGui::Separator();
            if (ImGui::MenuItem(trLabel("Uninstall..."), nullptr, false, !p->isBuiltin)) {
                PluginInstall::askRemoval(p->id);
            }
            ImGui::EndPopup();
        }

        if (!p->manifest.dependencies.empty()) {
            std::string needs;
            for (const auto& id : p->manifest.dependencies) needs += (needs.empty() ? "" : ", ") + id;
            ImGui::Indent(28.0f);
            ImGui::TextDisabled(tr("Needs: %s"), needs.c_str());
            ImGui::Unindent(28.0f);
        }

        // Description row
        if (!p->manifest.description.empty()) {
            ImGui::Indent(28.0f);
            quietText(tr(p->manifest.description.c_str()));
            ImGui::Unindent(28.0f);
        }

        ImGui::Spacing();
        ImGui::PopID();
    }
    ImGui::EndChild();

    ImGui::Separator();
    ImGui::TextDisabled(tr("%zu plugins - %s total on disk"),
                        rows.size(), humanSize(totalSize).c_str());
    const char* const hint = tr("Ctrl+Shift+X to toggle this panel");
    const char* const bar = "  |  ";
    ImGui::SameLine();
    if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(hint).x + ImGui::CalcTextSize(bar).x) ImGui::NewLine();
    else {
        ImGui::TextDisabled("%s", bar);
        ImGui::SameLine(0.0f, 0.0f);
    }
    ImGui::TextDisabled("%s", hint);
}

void PluginManagerPanel::renderCommunityTab() {
    ImGui::TextWrapped(
        tr("Use the dedicated Community Browser for browsing and installing community plugins."));
    ImGui::Spacing();
    if (ImGui::Button(trLabel("Open Community Browser"))) {
        if (mOpenCommunityBrowser) mOpenCommunityBrowser();
    }
    ImGui::Spacing();
    ImGui::TextDisabled(tr("You can also install plugins by:"));
    ImGui::Bullet(); ImGui::Text(tr("Dropping a .zip onto the Studio window"));
    ImGui::Bullet(); ImGui::Text(tr("Calling bbfx.plugin.install(path) from the Console"));
}

} // namespace bbfx
