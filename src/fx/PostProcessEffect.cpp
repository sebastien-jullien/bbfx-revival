#include "PostProcessEffect.h"
#include <regex>
#include <algorithm>

namespace bbfx {

std::vector<std::string> PostProcessEffect::parseUniforms(const std::string& fragSource) {
    std::vector<std::string> result;
    // Match lines like: uniform float strength;
    // Exclude tex0, time (auto-bound by the stack)
    static const std::regex re(R"(uniform\s+float\s+(\w+)\s*;)");
    auto begin = std::sregex_iterator(fragSource.begin(), fragSource.end(), re);
    auto end = std::sregex_iterator();
    for (auto it = begin; it != end; ++it) {
        std::string name = (*it)[1].str();
        if (name != "tex0" && name != "time") {
            result.push_back(name);
        }
    }
    return result;
}

std::string effectMaterial(const std::string& name) {
    if (name == "Old TV") return "BBFx/OldTV";
    if (name == "B&W") return "BBFx/BlackAndWhite";
    return "BBFx/" + name;
}

std::vector<PostProcessCatalogueEntry> getAvailableEffects() {
    return {
        {"Look",                "BBFx/Look"},
        {"Vignette",            "BBFx/Vignette"},
        {"FilmGrain",           "BBFx/FilmGrain"},
        {"Invert",              "BBFx/Invert"},
        {"Posterize",           "BBFx/Posterize"},
        {"EdgeDetect",          "BBFx/EdgeDetect"},
        {"Pixelate",            "BBFx/Pixelate"},
        {"Barrel",              "BBFx/Barrel"},
        {"Kaleidoscope",        "BBFx/Kaleidoscope"},
        {"ChromaticAberration", "BBFx/ChromaticAberration"},
        {"VHS",                 "BBFx/VHS"},
        {"HeatDistort",         "BBFx/HeatDistort"},
        {"ASCII",               "BBFx/ASCII"},
        {"MotionTrail",         "BBFx/MotionTrail"},
        {"EdgeBlend",           "BBFx/EdgeBlend"},
        {"QuadWarp",            "BBFx/QuadWarp"},
        {"GridWarp",            "BBFx/GridWarp"},
        {"Bloom",               "BBFx/Bloom"},
        {"DOF",                 "BBFx/DOF"},
        {"BlackAndWhite",       "BBFx/BlackAndWhite"},
        {"Embossed",            "BBFx/Embossed"},
        {"OldTV",               "BBFx/OldTV"},
        {"Glass",               "BBFx/Glass"},
        {"Halftone",            "BBFx/Halftone"},
        {"CrossHatch",          "BBFx/CrossHatch"},
        {"OilPaint",            "BBFx/OilPaint"},
        {"ColorLUT",            "BBFx/ColorLUT"},
        {"RadialBlur",          "BBFx/RadialBlur"},
        {"FeedbackZoom",        "BBFx/FeedbackZoom"},
        {"MotionTrailFB",       "BBFx/MotionTrailFB"},
        {"Glitch",              "BBFx/Glitch"},
        {"Comic",               "BBFx/Comic"},
    };
}

} // namespace bbfx
