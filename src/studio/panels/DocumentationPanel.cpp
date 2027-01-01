#include "DocumentationPanel.h"
#include "PanelText.h"
#include "../MarkdownRenderer.h"
#include "../OpenExternal.h"
#include "../assistant/Documentation.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"
#include "../../core/UserPaths.h"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <utility>

namespace bbfx {

namespace fs = std::filesystem;

fs::path DocumentationPanel::folder() {
    std::error_code ec;
    if (const auto source = UserPaths::sourceDir(); !source.empty())
        if (const auto own = source / "docs" / "documentation"; fs::is_directory(own, ec)) return own;
    return UserPaths::programDir() / "docs" / "documentation";
}

/// Le texte d'un titre tel qu'une ancre l'écrit : « Ajuster une liaison » → « ajuster-une-liaison ».
static std::string anchorOf(const std::string& title) {
    std::string out;
    for (const char c : withoutAccents(title)) {
        if (std::isalnum(static_cast<unsigned char>(c))) out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        else if ((c == ' ' || c == '-') && !out.empty() && out.back() != '-') out += '-';
    }
    return out;
}

bool DocumentationPanel::read(const std::string& page, const std::string& section) {
    // Un nom de page vient parfois de l'assistant ou d'un lien : jamais hors du dossier.
    const auto name = fs::path(page).lexically_normal().generic_string();
    if (name.empty() || name.starts_with("..") || fs::path(name).is_absolute() || name.find(':') != std::string::npos) return false;
    std::ifstream in(folder() / (name + ".md"), std::ios::binary);
    if (!in) return false;
    mParts = {{}};
    mPage = name;
    mWanted = anchorOf(section);
    mTop = mWanted.empty();
    bool code = false;
    std::string picture;
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.starts_with("```")) code = !code;
        if (!code && line.starts_with("![")) {              // les images sont dans la version en ligne
            picture = '*' + line.substr(2, line.find(']') - 2) + '*';
            continue;
        }
        if (!code && !picture.empty() && line == picture) continue;
        picture.clear();
        if (const auto marks = line.find_first_not_of('#'); !code && marks != std::string::npos && marks > 0 && marks < 7 && line[marks] == ' ')
            mParts.push_back({line.substr(marks + 1), {}});
        mParts.back().text += line + '\n';
    }
    if (!mWanted.empty() && std::none_of(mParts.begin(), mParts.end(), [this](const auto& part) { return anchorOf(part.title) == mWanted; })) {
        mWanted.clear();        // cette partie n'existe pas : le haut de la page
        mTop = true;
    }
    return true;
}

bool DocumentationPanel::show(const std::string& page, const std::string& section) {
    const auto before = mPage;
    if (!read(page, section)) return false;
    if (!before.empty() && before != mPage) mBefore.push_back(before);
    mSearch[0] = 0;             // la page prend la place des résultats
    return true;
}

void DocumentationPanel::follow(const std::string& link) {
    if (isOpenableLink(link)) {
        openLink(link);
        return;
    }
    const auto mark = link.find('#');
    const auto file = link.substr(0, mark), section = mark == std::string::npos ? std::string() : link.substr(mark + 1);
    if (file.empty()) {
        mWanted = anchorOf(section);
        return;
    }
    if (!file.ends_with(".md")) return;
    show((fs::path(mPage).parent_path() / file).replace_extension().generic_string(), section);
}

void DocumentationPanel::render(bool* open) {
    if (!*open) return;
    if (mPage.empty()) read("index", {});
    const auto* view = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(view->GetWorkCenter(), ImGuiCond_FirstUseEver, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({std::min(720.0f, view->WorkSize.x * 0.95f), std::min(640.0f, view->WorkSize.y * 0.95f)}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(trLabel("Documentation"), open)) return ImGui::End();
    ImGui::BeginDisabled(mBefore.empty());
    if (ImGui::Button(trLabel("Back"))) {
        const auto page = mBefore.back();
        mBefore.pop_back();
        read(page, {});
        mSearch[0] = 0;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Contents"))) {
        show("index");
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##docSearch", tr("Search the documentation..."), mSearch, sizeof mSearch);
    ImGui::Separator();
    if (ImGui::BeginChild("##page")) {
        if (mSearch[0] && library) {
            if (mSearched != mSearch) {
                mSearched = mSearch;
                mFound = library().links(mSearched);
            }
            MarkdownRenderer::draw(mFound.empty() ? tr("Nothing found. The documentation is written in French.") : mFound, [this](const std::string& link) {
                const auto mark = link.find('#');
                show(link.substr(0, mark), mark == std::string::npos ? std::string() : link.substr(mark + 1));
            });
        } else {
            if (std::exchange(mTop, false)) ImGui::SetScrollY(0.0f);
            // Un lien suivi change la page : le dessin en cours finit sur la sienne.
            std::string followed;
            for (std::size_t i = 0; i < mParts.size(); ++i) {
                ImGui::PushID(static_cast<int>(i));
                if (!mWanted.empty() && anchorOf(mParts[i].title) == mWanted) {
                    ImGui::SetScrollHereY(0.0f);
                    mWanted.clear();
                }
                MarkdownRenderer::draw(mParts[i].text, [&](const std::string& link) { followed = link; });
                ImGui::PopID();
            }
            if (!followed.empty()) follow(followed);
        }
    }
    ImGui::EndChild();
    ImGui::End();
}

} // namespace bbfx
