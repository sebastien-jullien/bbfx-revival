#pragma once

#include "../core/AnimationNode.h"
#include "../core/ParamSpec.h"
#include "TheoraClip.h"
#include <memory>

namespace bbfx {

class TheoraClipNode : public AnimationNode {
public:
    /// Backward-compatible: when called with a single argument, the node name
    /// defaults to "TheoraClipNode" (legacy behavior). Newer call sites should
    /// pass an explicit name first to support multiple instances.
    explicit TheoraClipNode(const std::string& filename);
    TheoraClipNode(const std::string& name, const std::string& filename);
    ~TheoraClipNode() override;
    void update() override;
    std::string getTypeName() const override { return "TheoraClipNode"; }

    void play() { if (mClip) mClip->play(); }
    void pause() { if (mClip) mClip->pause(); }
    void stop() { if (mClip) mClip->stop(); }

    /// Nul quand la vidéo n'a pas pu être ouverte : getErrorText() dit pourquoi.
    TheoraClip* getClip() { return mClip.get(); }

    /// Read-only ParamSpec mirror name: `material_out` — exposes
    /// `mClip->getMaterialName()` for downstream consumers (MaterialBridgeNode
    /// Lot T routing video → mesh, VideoCrossfade chaining, etc.). Empty
    /// string when the clip is dormant (file missing / not yet initialized).
    /// Pattern aligned with VideoCrossfadeNode/VideoSlicerNode/VideoLibraryNode.
    /// Output port `material_ready` (FLOAT 0/1) is 1.0 while the clip is playing.

private:
    /// Ouvre la vidéo ; illisible, le nœud reste et dit pourquoi.
    void open(const std::string& filename);

    std::string                 mLoadedFile;
    ParamSpec                   mSpec;
    std::unique_ptr<TheoraClip> mClip;
    bool                        mLastPlay = false;
    bool                        mLastReverse = false;
    std::string                 mLoadedReverseFile;
    float                       mLastTimeControl = -1.0f;
};

} // namespace bbfx
