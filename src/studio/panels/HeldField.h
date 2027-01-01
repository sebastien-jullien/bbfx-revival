#pragma once

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <cstdlib>
#include <string>
#include <utility>

namespace bbfx {

/// Des champs qui ne donnent leur valeur qu'une fois la saisie finie : à mi-chemin, un nombre ou une adresse en désigne un autre.
/// Un seul objet suffit à tous les champs d'un panneau.
class HeldField {
public:
    /// Vrai quand une valeur nouvelle est validée : `value` la porte alors. Échap, ou la même valeur retapée, ne change rien.
    bool text(const char* id, const char* hint, std::string& value, ImGuiInputTextFlags flags = 0) {
        const ImGuiID me = ImGui::GetID(id);
        const int frame = ImGui::GetFrameCount();
        // Le brouillon ne vaut que si le champ était tenu à l'image d'avant.
        auto* held = mNow.id == me ? &mNow : mLeft.id == me ? &mLeft : nullptr;
        if (held && held->frame != frame - 1) held = nullptr;
        std::string typed = held ? held->text : value;
        ImGui::InputTextWithHint(id, hint, &typed, flags);
        if (ImGui::IsItemActive()) {
            if (mNow.id != me) mLeft = std::exchange(mNow, {});         // le champ d'avant finit sa saisie à l'image suivante
            mNow = {me, frame, std::move(typed)};
            return false;
        }
        if (!held || !ImGui::IsItemDeactivated()) return false;
        *held = {};
        if (typed == value) return false;
        value = std::move(typed);
        return true;
    }

    /// Un nombre entier, ramené entre `low` et `most`. Effacé ou illisible, il ne change pas.
    bool number(const char* id, int& value, int low, int most) {
        auto typed = std::to_string(value);
        if (!text(id, "", typed, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_AutoSelectAll)) return false;
        char* end = nullptr;
        const long long read = std::strtoll(typed.c_str(), &end, 10);
        const int kept = static_cast<int>(std::clamp<long long>(read, low, most));
        if (end == typed.c_str() || kept == value) return false;
        value = kept;
        return true;
    }

private:
    struct Held {
        ImGuiID id = 0;
        int frame = -2;
        std::string text;
    };
    Held mNow, mLeft;               // le champ tenu, et celui qu'on vient de quitter
};

} // namespace bbfx
