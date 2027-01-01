#pragma once
#include <string>
#include <vector>
#include <imgui.h>

namespace bbfx {

enum class ToastSeverity { Info, Warning, Error };

/// Messages brefs, empilés au-dessus d'un coin de l'écran.
class ToastSystem {
public:
    static ToastSystem& instance();

    void toast(const std::string& message,
               ToastSeverity severity = ToastSeverity::Info,
               float durationSec = 3.0f);

    /// Un message qui contient ce texte est affiché en ce moment.
    bool isShowing(const std::string& text) const {
        for (const auto& t : mToasts) if (t.message.find(text) != std::string::npos) return true;
        return false;
    }

    void clear() { mToasts.clear(); }
    /// Retire ce message : ce qu'il annonçait n'est plus vrai.
    void dismiss(const std::string& message) { std::erase_if(mToasts, [&](const Toast& one) { return one.message == message; }); }

    /// À appeler à chaque image. `corner` : coin en bas à droite de la pile.
    void render(ImVec2 corner);

private:
    ToastSystem() = default;

    struct Toast {
        std::string message;
        ToastSeverity severity;
        float remaining;  // seconds left
        float total;      // total duration
    };
    std::vector<Toast> mToasts;
    static constexpr int kMaxToasts = 3;
};

} // namespace bbfx
