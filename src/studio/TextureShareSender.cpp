#include "TextureShareSender.h"
#include "../core/Language.h"
#include <iostream>
#include <utility>

namespace bbfx {

// ── NullTextureSender — no-op fallback ──────────────────────────────────────

class NullTextureSender : public TextureShareSender {
public:
    void setName(const std::string& name) override { mName = name; }

    bool init(int /*width*/, int /*height*/) override {
        static bool sTold = false;      // redemandé à chaque image : dit une fois
        if (!std::exchange(sTold, true)) std::cout << "[TextureShare] No backend available - texture sharing disabled." << std::endl;
        return false;
    }

    bool sendTexture(unsigned int /*glTextureId*/, int /*width*/, int /*height*/) override {
        return false;
    }

    void release() override {}

    bool isInitialised() const override { return false; }
    const std::string& getName() const override { return mName; }
    const char* backendName() const override { return "None"; }

private:
    std::string mName = "BBFx Output";
};

// ── Factory ─────────────────────────────────────────────────────────────────

// Spout et DMA-BUF sont préparés (SpoutTextureSender, DmaBufTextureSender), mais leur envoi n'est pas écrit : rien n'est
// envoyé, même compilé avec leur option, et l'interface le dit partout.
std::unique_ptr<TextureShareSender> createTextureSender() { return std::make_unique<NullTextureSender>(); }

const char* getTextureShareLabel() { return tr("Texture sharing"); }

bool isTextureShareAvailable() { return false; }

} // namespace bbfx
