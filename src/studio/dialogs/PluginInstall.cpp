#include "PluginInstall.h"
#include "../panels/PanelText.h"
#include "../../core/Language.h"
#include "../../core/LeftRunning.h"

#include "PermissionPromptDialog.h"
#include "../ToastSystem.h"
#include "../../network/HttpClient.h"
#include "../../network/ZipExtractor.h"
#include "../../plugin/CommunityIndex.h"
#include "../../plugin/PluginManager.h"
#include "../../plugin/PluginManifest.h"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <fstream>
#include <future>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace bbfx::PluginInstall {

namespace {

fs::path freshPath(const char* stem, const char* extension) {
    std::error_code ec;
    fs::path folder = fs::temp_directory_path(ec);
    if (ec) folder = fs::current_path();
    return folder / (stem + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + extension);
}

void say(const std::string& text, ToastSeverity severity) { ToastSystem::instance().toast(text, severity, severity == ToastSeverity::Error ? 6.0f : 4.0f); }

/// Dossier du manifeste : la racine du ZIP, ou son seul sous-dossier.
fs::path pluginRoot(const fs::path& folder) {
    std::error_code ec;
    if (fs::exists(folder / "manifest.json", ec)) return folder;
    std::vector<fs::path> inside;
    for (const auto& entry : fs::directory_iterator(folder, ec)) inside.push_back(entry.path());
    return inside.size() == 1 && fs::exists(inside[0] / "manifest.json", ec) ? inside[0] : fs::path();
}

std::string sRemoving;   // plugin dont on demande s'il faut l'effacer

struct Unpacking {
    fs::path folder;
    std::future<std::string> work;      // rend la raison d'un échec, vide s'il n'y en a pas
};
std::vector<Unpacking> sUnpacking;

/// Décompresse dans un autre fil ; `ours` : le ZIP est à nous, il s'efface ensuite.
void unpack(const fs::path& zip, bool ours) {
    const auto folder = freshPath("bbfx_install_", "");
    sUnpacking.push_back({folder, std::async(std::launch::async, [zip, folder, ours] {
        std::string error;
        if (ZipExtractor::extract(zip, folder, ZipExtractor::Options{}, error)) error.clear();
        else if (error.empty()) error = "unreadable zip";
        std::error_code ec;
        if (ours) fs::remove(zip, ec);
        return error;
    })});
}

/// Le ZIP est décompressé dans `folder` : montre les droits du plugin, ou dit pourquoi il ne s'installe pas.
void askFor(const fs::path& folder, const std::string& why) {
    const auto cleanup = [folder] {
        std::error_code ec;
        fs::remove_all(folder, ec);
    };
    const auto fail = [&cleanup](const std::string& reason) {
        cleanup();
        say(trWith("Install failed: {}", reason), ToastSeverity::Error);
    };
    if (!why.empty()) return fail(why);
    const fs::path root = pluginRoot(folder);
    if (root.empty()) return fail(tr("manifest.json not found in zip"));

    std::ifstream file(root / "manifest.json");
    const auto document = nlohmann::json::parse(file, nullptr, false);
    file.close();
    if (document.is_discarded()) return fail(tr("manifest.json cannot be read"));
    std::string error;
    const auto manifest = PluginManifest::fromJson(document, error);
    if (!manifest) return fail(error);

    PermissionPromptDialog::instance().open(*manifest,
        [root, cleanup] {
            later([root, cleanup] {
                std::string problem;
                const auto id = PluginManager::instance().installFromPath(root, &problem);
                cleanup();
                if (id.empty()) say(trWith("Install failed: {}", problem), ToastSeverity::Error);
                else say(trWith("Installed '{}'", id), ToastSeverity::Info);
            });
        },
        [cleanup] {
            cleanup();
            say(tr("Install cancelled"), ToastSeverity::Info);
        });
}

} // namespace

std::function<void(std::function<void()>)> later = [](std::function<void()> what) { what(); };

std::string refusal(const CommunityIndexEntry& entry) {
    const auto& url = entry.downloadUrl;
    if (url.empty()) return tr("it gives no address to download it");
    const auto starts = [&url](const char* with) { return url.rfind(with, 0) == 0; };
    // Ce même PC ne passe par aucun réseau : c'est ainsi qu'un auteur essaie son catalogue.
    if (!starts("https://") && !starts("http://127.0.0.1:")) return tr("its address is not secure (https is required)");
    const bool print = entry.sha256.size() == 64
        && std::all_of(entry.sha256.begin(), entry.sha256.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
    if (!print) return tr("it gives no SHA-256 to compare the file with");
    return {};
}

void fromCatalog(const CommunityIndexEntry& entry) {
    if (const auto why = refusal(entry); !why.empty()) return say(trWith("Not installed: {}: {}", entry.name, why), ToastSeverity::Error);
    say(trWith("Downloading {}...", entry.name), ToastSeverity::Info);
    HttpDownloadRequest request;
    request.url = entry.downloadUrl;
    request.destPath = freshPath("bbfx_download_", ".zip").string();
    request.expectedSha256 = entry.sha256;
    request.timeoutSeconds = 300;
    request.onComplete = [name = entry.name](bool ok, const std::string& path, const std::string& error) {
        if (ok) return unpack(path, true);
        say(trWith("Install failed: {}: {}", name, error), ToastSeverity::Error);
        std::error_code ec;
        fs::remove(path, ec);
    };
    HttpClient::instance().download(std::move(request));
}

void fromZip(const fs::path& zip) { unpack(zip, false); }

void follow() {
    for (std::size_t i = 0; i < sUnpacking.size();) {
        if (!isOver(sUnpacking[i].work)) { ++i; continue; }
        const auto folder = sUnpacking[i].folder;
        const auto why = sUnpacking[i].work.get();
        sUnpacking.erase(sUnpacking.begin() + static_cast<std::ptrdiff_t>(i));
        askFor(folder, why);
    }
}

void askRemoval(const std::string& id) { sRemoving = id; }

void drawQuestion() {
    if (sRemoving.empty()) return;
    static constexpr const char* kTitle = trLater("Remove plugin");
    if (!openQuestion(kTitle)) return;
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal(trLabel(kTitle), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    auto& plugins = PluginManager::instance();
    ImGui::Text(tr("Remove \"%s\" from this PC?"), sRemoving.c_str());
    ImGui::TextDisabled(tr("Its folder is deleted, with everything in it."));
    std::string stopped;
    for (const auto& id : plugins.runningUsersOf(sRemoving)) stopped += (stopped.empty() ? "" : ", ") + id;
    if (!stopped.empty()) ImGui::TextDisabled(tr("These plugins need it and stop: %s"), stopped.c_str());
    ImGui::Separator();
    const bool cancel = wideButton(trLabel("Cancel"), 120.0f);
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    const bool remove = wideButton(trLabel("Remove"), 120.0f);
    if (cancel || remove || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        const auto id = std::exchange(sRemoving, {});
        ImGui::CloseCurrentPopup();
        if (remove) later([id] {
            if (PluginManager::instance().uninstall(id)) say(trWith("Removed '{}'", id), ToastSeverity::Info);
            else say(trWith("'{}' could not be removed", id), ToastSeverity::Error);
        });
    }
    ImGui::EndPopup();
}

} // namespace bbfx::PluginInstall
