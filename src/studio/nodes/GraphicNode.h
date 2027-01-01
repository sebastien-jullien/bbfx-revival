#pragma once

#include "../../core/Gl.h"
#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../../fx/OwnedTexture.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"

#include <array>
#include <memory>
#include <string>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Des formes nettes à plat, en deux couches qui se croisent (graphic.glsl). L'image se donne aux autres nœuds, et se
/// montre aussi d'elle-même, au fond, devant tout ou sur un panneau : elle est alors calculée à la définition de la vue.
class GraphicNode : public AnimationNode {
public:
    GraphicNode(const std::string& name, Ogre::SceneManager* scene);
    ~GraphicNode() override;
    void update() override;
    void restartAt(double seconds) override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "GraphicNode"; }

private:
    float in(const std::string& name) const;
    int pick(const char* name) const;
    bool redrawIsLinked() const;
    /// Les deux couches, leur croisement et leurs carreaux, tels que réglés ou tirés au sort.
    struct Layer { float kind = -1.0f, size = 0.7f, repeat = 1.0f, fill = 0.5f, x = 0.0f, y = 0.0f, turn = 0.0f; };
    struct Drawing { Layer one, two; float crossing = 0.0f, tiles = 1.0f; bool alternate = false; };
    Drawing asSet() const;
    static Drawing drawn(long long number);
    void gather();
    void place();
    void show(bool shown);

    /// Les valeurs communes aux deux programmes ; graphic.glsl dit ce que porte chacune.
    static constexpr std::size_t kValues = 26, kNotes = 10;

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    std::unique_ptr<OwnMatter> mMatter;
    std::unique_ptr<ColorSetting> mColor, mSecond, mGround;
    ParamSpec mSpec;
    std::string mName, mShown, mWorn;
    OwnedTexture mTexture;
    std::array<Ogre::Vector4, kValues> mValues{};
    std::array<Pace, 2> mSteps, mTurns;
    Pace mWaves;
    int mPlace = -1;
    long long mByHand = 0, mPlayed = 0;     ///< dessins demandés par « Redraw », en direct et dans la relecture en cours
    bool mAsked = false;
    gl::Program mProgram{"graphic.frag"};
};

} // namespace bbfx
