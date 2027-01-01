#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/ParamSpec.h"
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

/// MultiTextureBankNode — indexed 2D bank of texture presets (each preset
/// holds N slots, typically a {gray, color} pair). Direct equivalent of the
/// BBFx 2006 `mux()` Lua helper (cf. setFanions.textures.lua:233-246).
///
/// Encoding of the `presets` ParamSpec string: rows separated by ';',
/// columns separated by '|'. E.g. "a|b;c|d;e|f" = 3 presets x 2 slots.
class MultiTextureBankNode : public AnimationNode {
public:
    enum class Mode { Sequential, Random, BpmSynced };

    explicit MultiTextureBankNode(const std::string& name);
    ~MultiTextureBankNode() override = default;

    void update() override;
    /// Un export part de la place demandée par `preset_index` ; le direct retrouve ensuite la sienne.
    void restartAt(double) override;
    void holdCount() override;
    void giveCountBack() override;
    std::string getTypeName() const override { return "MultiTextureBankNode"; }

    int  getPresetIndex() const { return mPresetIndex; }
    int  getPresetCount() const { return (int)mPresets.size(); }
    int  getSlotCount()   const { return mSlotCount; }
    Mode getMode()        const { return mMode; }
    const std::string& getSlotTexture(int slot) const;

private:
    ParamSpec mSpec;
    std::vector<std::vector<std::string>> mPresets;
    int  mPresetIndex = 0;
    int  mSlotCount = 2;
    Mode mMode = Mode::Sequential;

    std::string mPrevPresetsCsv;
    int  mPrevSlotCount = -1;

    bool mPrevNextState = false;
    bool mPrevPrevState = false;
    int  mPrevGotoIndex = -1;
    int  mPrevPresetIndexInput = -1;

    BeatGrid mBeatGrid;

    long long mLuck = 0, mDraws = 0;    // tirages : le nom du nœud, puis leur nombre
    std::optional<int> mHeld;           // place du direct, gardée pendant un export

    void parsePresetsIfChanged();
    int  pickRandomNext();
    int  startPlace() const;
    void writeMirrors();
};

} // namespace bbfx
