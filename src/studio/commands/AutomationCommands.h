#pragma once

#include "../../core/Language.h"
#include "CommandManager.h"
#include "../../core/AutomationData.h"
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

// ── Lane Commands ───────────────────────────────────────────────────────────

class AddLaneCommand : public Command {
public:
    AddLaneCommand(AutomationData* data, const AutomationLane& lane)
        : mData(data), mLane(lane) {}
    void execute() override { mData->lanes.push_back(mLane); ++mData->edits; }
    void undo() override { if (!mData->lanes.empty()) mData->lanes.pop_back(); ++mData->edits; }
    std::string description() const override { return tr("Add automation lane"); }
private:
    AutomationData* mData;
    AutomationLane mLane;
};

class DeleteLaneCommand : public Command {
public:
    DeleteLaneCommand(AutomationData* data, int laneIdx)
        : mData(data), mIdx(laneIdx) {}
    void execute() override {
        mSaved = mData->lanes[mIdx];
        mData->lanes.erase(mData->lanes.begin() + mIdx);
        ++mData->edits;
    }
    void undo() override {
        mData->lanes.insert(mData->lanes.begin() + mIdx, mSaved);
        ++mData->edits;
    }
    std::string description() const override { return tr("Delete automation lane"); }
private:
    AutomationData* mData;
    int mIdx;
    AutomationLane mSaved;
};

class AssignLanePortCommand : public Command {
public:
    AssignLanePortCommand(AutomationData* data, int laneIdx,
                          const std::string& nodeName, const std::string& portName,
                          const std::string& displayName, float minVal, float maxVal)
        : mData(data), mIdx(laneIdx),
          mNewNode(nodeName), mNewPort(portName), mNewDisplay(displayName),
          mNewMin(minVal), mNewMax(maxVal) {}
    void execute() override {
        auto& l = mData->lanes[mIdx];
        mOldId = l.id; mOldNode = l.nodeName; mOldPort = l.portName; mOldDisplay = l.displayName;
        mOldMin = l.minVal; mOldMax = l.maxVal;
        l.nodeName = mNewNode; l.portName = mNewPort; l.displayName = mNewDisplay;
        l.id = mNewNode + "." + mNewPort;
        l.minVal = mNewMin; l.maxVal = mNewMax;
        for (const auto& kf : l.keyframes) l.include(kf.value);     // ses images clés restent dans le tracé
        ++mData->edits;
    }
    void undo() override {
        auto& l = mData->lanes[mIdx];
        l.nodeName = mOldNode; l.portName = mOldPort; l.displayName = mOldDisplay;
        l.id = mOldId;
        l.minVal = mOldMin; l.maxVal = mOldMax;
        ++mData->edits;
    }
    std::string description() const override { return tr("Assign lane port"); }
private:
    AutomationData* mData;
    int mIdx;
    std::string mNewNode, mNewPort, mNewDisplay, mOldId, mOldNode, mOldPort, mOldDisplay;
    float mNewMin, mNewMax, mOldMin, mOldMax;
};

// ── Images clés ─────────────────────────────────────────────────────────────

/// Un geste sur les images clés d'une piste : l'annulation rend la liste et la plage d'avant, telles quelles. Un geste qui
/// en touche plusieurs se fait d'un seul `SetKeyframesCommand` : une clé déplacée seule changerait le rang des suivantes.
class LaneCommand : public Command {
public:
    LaneCommand(AutomationData* data, int laneIdx) : mData(data), mLaneIdx(laneIdx) {}
    void execute() final {
        auto& lane = mData->lanes[mLaneIdx];
        mBefore = lane.keyframes;
        mMin = lane.minVal;
        mMax = lane.maxVal;
        change(lane);
        ++mData->edits;
    }
    void undo() final {
        auto& lane = mData->lanes[mLaneIdx];
        lane.keyframes = mBefore;
        lane.minVal = mMin;
        lane.maxVal = mMax;
        ++mData->edits;
    }
protected:
    virtual void change(AutomationLane& lane) = 0;
    static bool has(const AutomationLane& lane, int index) { return index >= 0 && index < static_cast<int>(lane.keyframes.size()); }
private:
    AutomationData* mData;
    int mLaneIdx;
    std::vector<Keyframe> mBefore;
    float mMin = 0.0f, mMax = 1.0f;
};

class AddKeyframeCommand : public LaneCommand {
public:
    AddKeyframeCommand(AutomationData* data, int laneIdx, const Keyframe& kf) : LaneCommand(data, laneIdx), mKf(kf) {}
    std::string description() const override { return tr("Add keyframe"); }
protected:
    void change(AutomationLane& lane) override { AutomationData::insertKeyframe(lane, mKf); }
private:
    Keyframe mKf;
};

class DeleteKeyframeCommand : public LaneCommand {
public:
    DeleteKeyframeCommand(AutomationData* data, int laneIdx, int kfIdx) : LaneCommand(data, laneIdx), mKfIdx(kfIdx) {}
    std::string description() const override { return tr("Delete keyframe"); }
protected:
    void change(AutomationLane& lane) override {
        if (has(lane, mKfIdx)) lane.keyframes.erase(lane.keyframes.begin() + mKfIdx);
    }
private:
    int mKfIdx;
};

class MoveKeyframeCommand : public LaneCommand {
public:
    MoveKeyframeCommand(AutomationData* data, int laneIdx, int kfIdx, float newBeat, float newValue)
        : LaneCommand(data, laneIdx), mKfIdx(kfIdx), mNewBeat(newBeat), mNewValue(newValue) {}
    std::string description() const override { return tr("Move keyframe"); }
protected:
    void change(AutomationLane& lane) override {
        if (!has(lane, mKfIdx)) return;
        auto& kfs = lane.keyframes;
        kfs[mKfIdx].value = mNewValue;
        lane.include(mNewValue);
        if (kfs[mKfIdx].beat == mNewBeat) return;       // le même temps : elle garde son rang
        Keyframe moved = kfs[mKfIdx];
        moved.beat = mNewBeat;
        kfs.erase(kfs.begin() + mKfIdx);
        AutomationData::insertKeyframe(lane, moved);
    }
private:
    int mKfIdx;
    float mNewBeat, mNewValue;
};

/// Toutes les images clés d'une piste, remplacées d'un coup.
class SetKeyframesCommand : public LaneCommand {
public:
    SetKeyframesCommand(AutomationData* data, int laneIdx, std::vector<Keyframe> keyframes, std::string title)
        : LaneCommand(data, laneIdx), mKeyframes(std::move(keyframes)), mTitle(std::move(title)) {
        AutomationData::sort(mKeyframes);
    }
    std::string description() const override { return mTitle; }
protected:
    void change(AutomationLane& lane) override {
        lane.keyframes = mKeyframes;
        for (const auto& kf : mKeyframes) lane.include(kf.value);
    }
private:
    std::vector<Keyframe> mKeyframes;
    std::string mTitle;
};

class SetInterpolationModeCommand : public LaneCommand {
public:
    SetInterpolationModeCommand(AutomationData* data, int laneIdx, int kfIdx, InterpolationMode newMode)
        : LaneCommand(data, laneIdx), mKfIdx(kfIdx), mNewMode(newMode) {}
    std::string description() const override { return tr("Set interpolation mode"); }
protected:
    void change(AutomationLane& lane) override { if (has(lane, mKfIdx)) lane.keyframes[mKfIdx].mode = mNewMode; }
private:
    int mKfIdx;
    InterpolationMode mNewMode;
};

/// Les poignées d'une image clé de Bézier. Seule leur hauteur compte : leur largeur ne change pas la courbe.
class SetTangentCommand : public LaneCommand {
public:
    SetTangentCommand(AutomationData* data, int laneIdx, int kfIdx, float in, float out)
        : LaneCommand(data, laneIdx), mKfIdx(kfIdx), mIn(in), mOut(out) {}
    std::string description() const override { return tr("Set tangent"); }
protected:
    void change(AutomationLane& lane) override {
        if (!has(lane, mKfIdx)) return;
        lane.keyframes[mKfIdx].tangentInValue = mIn;
        lane.keyframes[mKfIdx].tangentOutValue = mOut;
    }
private:
    int mKfIdx;
    float mIn, mOut;
};

// ── Cue Marker Commands ─────────────────────────────────────────────────────

class AddCueMarkerCommand : public Command {
public:
    AddCueMarkerCommand(AutomationData* data, const CueMarker& cue)
        : mData(data), mCue(cue) {}
    void execute() override {
        auto& cues = mData->cueMarkers;
        auto it = std::lower_bound(cues.begin(), cues.end(), mCue.beat,
            [](const CueMarker& c, float b) { return c.beat < b; });
        mIdx = static_cast<int>(it - cues.begin());
        cues.insert(it, mCue);
        ++mData->edits;
    }
    void undo() override {
        mData->cueMarkers.erase(mData->cueMarkers.begin() + mIdx);
        ++mData->edits;
    }
    std::string description() const override { return tr("Add cue marker"); }
private:
    AutomationData* mData;
    CueMarker mCue;
    int mIdx = 0;
};

class DeleteCueMarkerCommand : public Command {
public:
    DeleteCueMarkerCommand(AutomationData* data, int idx)
        : mData(data), mIdx(idx) {}
    void execute() override {
        mSaved = mData->cueMarkers[mIdx];
        mData->cueMarkers.erase(mData->cueMarkers.begin() + mIdx);
        ++mData->edits;
    }
    void undo() override {
        mData->cueMarkers.insert(mData->cueMarkers.begin() + mIdx, mSaved);
        ++mData->edits;
    }
    std::string description() const override { return tr("Delete cue marker"); }
private:
    AutomationData* mData;
    int mIdx;
    CueMarker mSaved;
};

class RenameCueMarkerCommand : public Command {
public:
    RenameCueMarkerCommand(AutomationData* data, int idx, const std::string& newName)
        : mData(data), mIdx(idx), mNewName(newName) {}
    void execute() override {
        mOldName = mData->cueMarkers[mIdx].name;
        mData->cueMarkers[mIdx].name = mNewName;
    }
    void undo() override {
        mData->cueMarkers[mIdx].name = mOldName;
    }
    std::string description() const override { return tr("Rename cue marker"); }
private:
    AutomationData* mData;
    int mIdx;
    std::string mNewName, mOldName;
};

// ── Trigger Event Commands ──────────────────────────────────────────────────

class AddTriggerEventCommand : public Command {
public:
    AddTriggerEventCommand(AutomationData* data, const TriggerEvent& te)
        : mData(data), mEvent(te) {}
    void execute() override {
        auto& evts = mData->triggerEvents;
        auto it = std::lower_bound(evts.begin(), evts.end(), mEvent.beat,
            [](const TriggerEvent& e, float b) { return e.beat < b; });
        mIdx = static_cast<int>(it - evts.begin());
        evts.insert(it, mEvent);
    }
    void undo() override {
        mData->triggerEvents.erase(mData->triggerEvents.begin() + mIdx);
    }
    std::string description() const override { return tr("Add trigger event"); }
private:
    AutomationData* mData;
    TriggerEvent mEvent;
    int mIdx = 0;
};

class DeleteTriggerEventCommand : public Command {
public:
    DeleteTriggerEventCommand(AutomationData* data, int idx)
        : mData(data), mIdx(idx) {}
    void execute() override {
        mSaved = mData->triggerEvents[mIdx];
        mData->triggerEvents.erase(mData->triggerEvents.begin() + mIdx);
    }
    void undo() override {
        mData->triggerEvents.insert(mData->triggerEvents.begin() + mIdx, mSaved);
    }
    std::string description() const override { return tr("Delete trigger event"); }
private:
    AutomationData* mData;
    int mIdx;
    TriggerEvent mSaved;
};

// ── Loop Region Command ─────────────────────────────────────────────────────

class SetLoopRegionCommand : public Command {
public:
    SetLoopRegionCommand(AutomationData* data, const LoopRegion& newRegion)
        : mData(data), mNew(newRegion) {}
    void execute() override {
        mOld = mData->loopRegion;
        mData->loopRegion = mNew;
    }
    void undo() override {
        mData->loopRegion = mOld;
    }
    std::string description() const override { return tr("Set loop region"); }
private:
    AutomationData* mData;
    LoopRegion mOld, mNew;
};

} // namespace bbfx
