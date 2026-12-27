#pragma once
#include "../core/PortRef.h"
#include <functional>
#include <string>

namespace bbfx {

class Animator;

/// Captures and interpolates the complete state of the DAG for crossfader A/B.
class DagSnapshot {
public:
    /// Capture ALL float port values from all registered nodes.
    void capture(Animator& animator);

    /// Interpolate between two snapshots and apply to DAG.
    /// t = 0.0 means 100% A, t = 1.0 means 100% B.
    /// Ports with active automation (if automationPortCheck provided) are skipped.
    static void apply(const DagSnapshot& a, const DagSnapshot& b, float t,
                      Animator& animator,
                      std::function<bool(const std::string&, const std::string&)> isAutomated = nullptr);

    const PortValues& getData() const { return mData; }
    void setData(PortValues data) { mData = std::move(data); }
    bool empty() const { return mData.empty(); }
    void clear() { mData.clear(); }
    void renameNode(const std::string& from, const std::string& to) { bbfx::renameNode(mData, from, to); }

private:
    PortValues mData;
};

} // namespace bbfx
