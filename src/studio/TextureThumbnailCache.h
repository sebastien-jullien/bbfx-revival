#pragma once
#include <imgui.h>
#include <string>
#include <set>

namespace bbfx {

/// Images d'OGRE montrées en petit par l'interface. Chacune se lit dans un autre fil la première fois qu'on la demande ;
/// un damier la remplace en attendant, et pour toujours si elle est illisible. Seulement depuis le fil de l'image.
class TextureThumbnailCache {
public:
    TextureThumbnailCache();
    ~TextureThumbnailCache();

    /// Le numéro de l'image pour ImGui, ou celui du damier.
    ImTextureID getThumbnail(const std::string& name);
    ImTextureID placeholder() const { return mPlaceholder; }

    /// Les images illisibles se retentent (contenus rechargés).
    void invalidate();

private:
    void createPlaceholder();

    std::set<std::string> mBroken;          // illisibles : ne pas les relire à chaque image
    ImTextureID mPlaceholder = 0;
    static constexpr int kThumbSize = 64;
};

} // namespace bbfx
