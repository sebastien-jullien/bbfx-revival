#include "BlendProfile.h"
#include "ReadNumber.h"
#include <algorithm>

namespace bbfx {

nlohmann::json BlendProfile::toJson() const {
    return {
        {"from",   "top"},
        {"left",   left},
        {"right",  right},
        {"top",    top},
        {"bottom", bottom},
        {"gamma",  gamma}
    };
}

void BlendProfile::fromJson(const nlohmann::json& j) {
    const auto side = [&j](const char* name) { return std::clamp(numberIn(j, name, 0.0f), 0.0f, 0.5f); };
    left   = side("left");
    right  = side("right");
    top    = side("top");
    bottom = side("bottom");
    gamma  = std::clamp(numberIn(j, "gamma", 2.2f), 1.0f, 3.0f);
    if (!j.contains("from")) *this = flipped();
}

} // namespace bbfx
