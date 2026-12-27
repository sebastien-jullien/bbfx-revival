#pragma once

#include "TheoraClip.h"

namespace bbfx {

/// Vidéo et sa jumelle inversée, ouvertes ensemble (API Lua `bbfx.ReversableClip`).
class ReversableClip : public TheoraClip {
public:
    ReversableClip(const std::string& forwardFile, const std::string& reverseFile, const std::string& instanceTag = "")
        : TheoraClip(forwardFile, instanceTag) { loadReverseStream(reverseFile); }

    void doReverse() { setReverse(!isReversed()); }
};

} // namespace bbfx
