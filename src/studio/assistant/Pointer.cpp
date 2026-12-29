#include "Pointer.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_te_engine.h>
#include <imgui_te_internal.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string_view>
#include <utility>

namespace bbfx::assistant {

static constexpr int kPatience = 40;                                // images laissées au panneau pour s'ouvrir
static constexpr auto kShown = std::chrono::seconds(7);

static bool sLooking = false;
static std::map<unsigned, std::vector<std::string>> sGiven;         // noms donnés par `nameItem`, par identité

void nameItem(const char* id, std::initializer_list<const char*> texts) {
    if (sLooking) sGiven[ImGui::GetID(id)].assign(texts.begin(), texts.end());
}

Pointer::Pointer() = default;
Pointer::~Pointer() = default;

static std::string plain(std::string_view text) {
    std::string out;
    for (const char c : withoutAccents(std::string(text)))
        if (std::isalnum(static_cast<unsigned char>(c))) out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

void Pointer::show(std::string window, std::string label, std::vector<std::string> ids) {
    mWindow = std::move(window);
    mLabel = plain(label);
    mIds = std::move(ids);
    mTexts = Language::instance().englishTexts();
    mTexts.push_back(label);
    mNames.clear();
    mSeen.clear();
    mFrames = 0;
    mBrought = false;
    mAnew = true;
    mState = State::Searching;
    sGiven.clear();
    sLooking = true;
}

int Pointer::fit(const char* label) const {
    const std::string_view text(label);
    const auto mark = text.find("##");
    const auto read = plain(text.substr(0, mark));
    const auto identity = mark == std::string_view::npos ? std::string() : plain(text.substr(mark));
    if (!read.empty() && read == mLabel) return 5;
    if (!identity.empty() && identity == mLabel) return 4;
    for (const auto& id : mIds)
        if (text.ends_with(id)) return 3;
    // Le relevé coupe un long texte à trente et un caractères.
    if (read.size() > 3 && (mLabel.starts_with(read) || read.starts_with(mLabel)) && !mLabel.empty()) return 2;
    return !mLabel.empty() && mLabel.size() > 3 && read.find(mLabel) != std::string::npos ? 1 : 0;
}

/// ImGui ne dit pas le nom d'une liste déroulante : on cherche lequel de nos textes donne cette identité.
const std::string& Pointer::nameOf(unsigned id, unsigned parent) {
    const auto [at, fresh] = mNames.try_emplace(id);
    if (fresh)
        for (const auto& text : mTexts)
            if (ImHashStr(text.c_str(), 0, parent) == id) { at->second = trLabel(text); break; }
    return at->second;
}

void Pointer::stop(ImGuiTestEngine& engine) {
    if (mItems && engine.GatherTask.OutList == mItems.get()) engine.GatherTask.Clear();
    mItems.reset();
    sLooking = false;
}

void Pointer::draw(ImGuiTestEngine* engine) {
    if (!engine || mState == State::Idle || (mState == State::Missing && !mItems)) return;
    if (std::exchange(mAnew, false)) {
        stop(*engine);
        sLooking = true;
    }
    if (mState == State::Found && Clock::now() > mUntil) {
        mState = State::Idle;
        return stop(*engine);
    }
    auto& task = engine->GatherTask;
    if (task.InParentID && (!mItems || task.OutList != mItems.get())) return;       // un essai de l'interface s'en sert
    auto* window = ImGui::FindWindowByName(trLabel(mWindow).c_str());
    const ImGuiTestItemInfo* best = nullptr;
    if (mItems) {
        int most = 0;
        for (const auto& item : *mItems) {
            if (!item.ID || item.TimestampMain != engine->FrameCount) continue;
            const std::string label = *item.DebugLabel ? std::string(item.DebugLabel) : nameOf(item.ID, item.ParentID);
            if (!label.empty() && label.front() != '#') mSeen.emplace(label.substr(0, label.find("##")));
            int good = fit(label.c_str());
            if (const auto given = sGiven.find(item.ID); given != sGiven.end())
                for (const auto& text : given->second) {
                    good = std::max(good, fit(trLabel(text).c_str()));
                    mSeen.emplace(tr(text));
                }
            if (good > most) most = good, best = &item;
        }
    }
    if (best && best->Window) {
        if (mState == State::Searching) {
            mState = State::Found;
            mUntil = Clock::now() + kShown;
        }
        if (!mBrought) {
            ImGui::ScrollToRect(best->Window, best->RectFull, ImGuiScrollFlags_KeepVisibleEdgeX | ImGuiScrollFlags_AlwaysCenterY);
            mBrought = true;
        }
        const float beat = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 6.0f), space = 3.0f + 3.0f * beat;
        const ImRect& at = best->RectFull;
        auto* list = ImGui::GetForegroundDrawList(best->Window->Viewport);
        list->PushClipRect(best->Window->OuterRectClipped.Min, best->Window->OuterRectClipped.Max);
        list->AddRect({at.Min.x - space, at.Min.y - space}, {at.Max.x + space, at.Max.y + space}, ImGui::GetColorU32({1.0f, 0.75f, 0.2f, 1.0f}), 4.0f, 0, 3.0f);
        list->PopClipRect();
    } else if (mState == State::Searching && ++mFrames > kPatience) {
        mState = State::Missing;
        return stop(*engine);
    }
    if (!window) return;
    if (!mItems) {
        // Un panneau caché derrière un onglet ne dessine rien : il passe devant.
        ImGui::SetWindowFocus(window->Name);
        mItems = std::make_unique<ImGuiTestItemList>();
    }
    task.InParentID = window->ID;
    task.InMaxDepth = 64;
    task.InLayerMask = (1 << ImGuiNavLayer_Main) | (1 << ImGuiNavLayer_Menu);
    task.OutList = mItems.get();
}

} // namespace bbfx::assistant
