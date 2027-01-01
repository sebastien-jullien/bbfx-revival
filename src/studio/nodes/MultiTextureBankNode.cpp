#include "MultiTextureBankNode.h"
#include "../../core/Chance.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <utility>

namespace bbfx {

MultiTextureBankNode::MultiTextureBankNode(const std::string& name)
    : AnimationNode(name)
{
    ParamDef pDef;
    pDef.name = "presets"; pDef.label = "Presets ('|'-cols, ';'-rows)";
    pDef.type = ParamType::STRING; pDef.stringVal = "";
    mSpec.addParam(pDef);

    ParamDef slotsDef;
    slotsDef.name = "slot_count"; slotsDef.label = "Slot Count";
    slotsDef.type = ParamType::INT;
    slotsDef.intVal = 2; slotsDef.minVal = 1; slotsDef.maxVal = 4;
    mSpec.addParam(slotsDef);

    ParamDef modeDef;
    modeDef.name = "mode"; modeDef.label = "Mode"; modeDef.type = ParamType::ENUM;
    modeDef.stringVal = "sequential";
    modeDef.choices = {"sequential", "random", "bpm_synced"};
    mSpec.addParam(modeDef);

    // Read-only mirrors of the slot textures (so other nodes / Inspector can read them).
    for (int i = 0; i < 4; ++i) {
        ParamDef sDef;
        sDef.name = "slot_" + std::to_string(i) + "_texture";
        sDef.label = "Slot " + std::to_string(i);
        sDef.type = ParamType::STRING; sDef.stringVal = "";
        sDef.readOnly = true;
        sDef.tooltip = "Read-only: live texture name in slot " + std::to_string(i)
                     + ". Link the output of the same slot to show it.";
        mSpec.addParam(sDef);
    }

    ParamDef first;
    first.name = "texture_out"; first.label = "Texture (out)"; first.type = ParamType::STRING; first.readOnly = true;
    first.tooltip = "The picture of slot 0, for a link that names no slot.";
    mSpec.addParam(first);

    setParamSpec(&mSpec);

    addInput(new AnimationPort("dt",            1.0f / 60.0f));
    addInput(new AnimationPort("preset_index",  0.0f));
    addInput(new AnimationPort("next_preset",   0.0f));
    addInput(new AnimationPort("prev_preset",   0.0f));
    addInput(new AnimationPort("goto_index",   -1.0f));

    addOutput(new AnimationPort("current_preset_index", 0.0f));
    for (int i = 0; i < 4; ++i) {
        const auto slot = "slot_" + std::to_string(i);
        addOutput(new AnimationPort(slot, 0.0f));
        setPortTooltip(slot, "The picture of this slot. Link it to an input that takes a picture: tex_a_source, material_source... 1 while there is one.");
    }

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("preset_index",         "Direct integer index of the active preset (overrides next/prev triggers).");
    setPortTooltip("next_preset",          "Trigger to advance to the next preset row (with wrap).");
    setPortTooltip("prev_preset",          "Trigger to go back to the previous preset row.");
    setPortTooltip("goto_index",           "Floored integer target. -1 = no request.");
    setPortTooltip("current_preset_index", "Active preset index (output, mirrors preset_index after edge resolution).");

    for (const char c : name) mLuck = (mLuck * 31 + static_cast<unsigned char>(c)) % 1000003;     // std::hash change d'un système à l'autre
}

const std::string& MultiTextureBankNode::getSlotTexture(int slot) const {
    static const std::string empty;
    if (mPresets.empty()) return empty;
    if (mPresetIndex < 0 || mPresetIndex >= (int)mPresets.size()) return empty;
    if (slot < 0 || slot >= (int)mPresets[mPresetIndex].size()) return empty;
    return mPresets[mPresetIndex][slot];
}

int MultiTextureBankNode::pickRandomNext() {
    const int n = static_cast<int>(mPresets.size());
    if (n <= 1) return 0;
    const int pick = Chance(mLuck + mDraws++).whole(0, n - 2);
    return pick + (pick >= mPresetIndex ? 1 : 0);
}

int MultiTextureBankNode::startPlace() const {
    const int asked = static_cast<int>(std::lround(getInputs().at("preset_index")->getValue()));
    return std::clamp(asked, 0, std::max(0, static_cast<int>(mPresets.size()) - 1));
}

void MultiTextureBankNode::holdCount() {
    if (!mHeld) mHeld = mPresetIndex;
    mPresetIndex = startPlace();
}

void MultiTextureBankNode::giveCountBack() {
    if (mHeld) mPresetIndex = *std::exchange(mHeld, std::nullopt);
}

void MultiTextureBankNode::restartAt(double) {
    mBeatGrid.restart();        // le saut jusqu'au départ d'un export ne compte pas pour des battements passés
    mDraws = 0;
    const auto* time = RootTimeNode::instance();
    if (mMode != Mode::BpmSynced || mPresets.empty() || !time) return;
    mPresetIndex = static_cast<int>(std::fmod(startPlace() + std::max(0.0, std::floor(time->getExactBeat())), static_cast<double>(mPresets.size())));
}

void MultiTextureBankNode::parsePresetsIfChanged() {
    auto* pParam = mSpec.getParam("presets");
    auto* sParam = mSpec.getParam("slot_count");
    if (!pParam) return;
    const int slots = sParam ? std::clamp(sParam->intVal, 1, 4) : 2;
    if (pParam->stringVal == mPrevPresetsCsv && slots == mPrevSlotCount) return;

    mPrevPresetsCsv = pParam->stringVal;
    mSlotCount = mPrevSlotCount = slots;

    mPresets.clear();
    std::istringstream rows(mPrevPresetsCsv);
    std::string row;
    while (std::getline(rows, row, ';')) {
        if (row.empty()) continue;
        std::vector<std::string> cols;
        std::istringstream c(row);
        std::string col;
        while (std::getline(c, col, '|')) {
            cols.push_back(col);        // une place vide reste vide : les suivantes ne se décalent pas
        }
        if (std::ranges::any_of(cols, [](const std::string& one) { return !one.empty(); })) {
            // Pad to slot_count with empty strings (or last)
            while ((int)cols.size() < mSlotCount) cols.push_back("");
            mPresets.push_back(std::move(cols));
        }
    }
    if (mPresetIndex >= (int)mPresets.size()) mPresetIndex = 0;
}

void MultiTextureBankNode::writeMirrors() {
    for (int i = 0; i < 4; ++i) {
        auto* mir = mSpec.getParam("slot_" + std::to_string(i) + "_texture");
        if (!mir) continue;
        if (i < (int)mSlotCount) {
            Preload::instance().follow(mir->stringVal, getSlotTexture(i));
        } else {
            mir->stringVal = "";
        }
        getOutputs().at("slot_" + std::to_string(i))->setValue(mir->stringVal.empty() ? 0.0f : 1.0f);
    }
    mSpec.getParam("texture_out")->stringVal = mSpec.getParam("slot_0_texture")->stringVal;
}

void MultiTextureBankNode::update() {
    if (!mEnabled) return;

    parsePresetsIfChanged();

    auto* modeParam = mSpec.getParam("mode");
    if (modeParam) {
        if      (modeParam->stringVal == "random")     mMode = Mode::Random;
        else if (modeParam->stringVal == "bpm_synced") mMode = Mode::BpmSynced;
        else                                           mMode = Mode::Sequential;
    }

    auto& in = getInputs();
    auto getf = [&in](const char* n, float d) {
        auto it = in.find(n);
        return (it != in.end()) ? it->second->getValue() : d;
    };

    // External index port (delta-detected)
    int reqIdx = static_cast<int>(std::lround(getf("preset_index", 0.0f)));
    if (reqIdx != mPrevPresetIndexInput) {
        if (!mPresets.empty() && reqIdx >= 0 && reqIdx < (int)mPresets.size()) {
            mPresetIndex = reqIdx;
        }
        mPrevPresetIndexInput = reqIdx;
    }

    auto edge = [](float v, bool& prev) {
        bool s = (v > 0.5f);
        bool e = (s && !prev);
        prev = s;
        return e;
    };
    if (edge(getf("next_preset", 0.0f), mPrevNextState) && !mPresets.empty()) {
        if (mMode == Mode::Random) mPresetIndex = pickRandomNext();
        else                       mPresetIndex = (mPresetIndex + 1) % (int)mPresets.size();
    }
    if (edge(getf("prev_preset", 0.0f), mPrevPrevState) && !mPresets.empty()) {
        int n = (int)mPresets.size();
        if (mMode == Mode::Random) mPresetIndex = pickRandomNext();
        else                       mPresetIndex = (mPresetIndex - 1 + n) % n;
    }
    // goto_index — port défaut -1.0 (sentinel "no request"). NE PAS appliquer
    // `+0.5f` AVANT le test de signe : static_cast<int>(-1.0+0.5)=static_cast<int>(-0.5)=0
    // (troncature vers 0) → triggerGoto(0) spurieux à la frame 1. (réf. TextureSetNode)
    float gv = getf("goto_index", -1.0f);
    if (gv >= 0.0f) {
        int g = static_cast<int>(std::lround(gv));
        if (g != mPrevGotoIndex) {
            if (!mPresets.empty()) mPresetIndex = std::clamp(g, 0, (int)mPresets.size() - 1);
            mPrevGotoIndex = g;
        }
    } else {
        mPrevGotoIndex = -1;       // la demande est finie : la même peut revenir
    }

    if (mMode == Mode::BpmSynced && !mPresets.empty()) {
        const auto* time = RootTimeNode::instance();
        const int steps = mBeatGrid.steps(time ? time->getBeat() : 0.0f, 1.0f);   // un pas par temps
        mPresetIndex = (mPresetIndex + steps) % static_cast<int>(mPresets.size());
    }

    auto& out = getOutputs();
    if (out.count("current_preset_index"))
        out.at("current_preset_index")->setValue((float)mPresetIndex);

    writeMirrors();
}

} // namespace bbfx

