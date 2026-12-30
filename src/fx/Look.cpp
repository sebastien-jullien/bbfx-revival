#include "Look.h"
#include "../core/Language.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

const std::vector<LookSetting>& lookSettings() {
    static const std::vector<LookSetting> settings = {
        {"exposure",        trLater("Exposure"),       1.0f,  0.0f, 8.0f, trLater("Brightness before the film curve")},
        {"light",           trLater("Overall light"),  1.0f,  0.0f, 1.0f, trLater("Dims the whole picture, colors unchanged: link a fader")},
        {"exact",           trLater("Exact colors"),   0.0f,  0.0f, 1.0f, trLater("1: colors exactly as painted, for flat graphics. No film curve, no mood, no vignette")},
        {"auto_exposure",   trLater("Auto exposure"),  0.0f,  0.0f, 1.0f, trLater("How much the exposure follows the brightness of the image")},
        {"bloom",           trLater("Glow"),           0.35f, 0.0f, 2.0f, trLater("Light spilling around the brightest parts")},
        {"bloom_threshold", trLater("Glow threshold"), 1.0f,  0.0f, 8.0f, trLater("Only what is brighter than this glows")},
        {"bloom_radius",    trLater("Glow size"),      0.65f, 0.0f, 1.0f, trLater("From a tight halo to a wide haze")},
        {"mood",            trLater("Mood"),           0.0f,  0.0f, static_cast<float>(moods().size() - 1), trLater("Colour mood; between two numbers, a blend of both")},
        {"mood_amount",     trLater("Mood amount"),    1.0f,  0.0f, 1.0f, trLater("Strength of the mood")},
        {"table_amount",    trLater("Table amount"),   1.0f,  0.0f, 1.0f, trLater("Strength of the color table")},
        {"temperature",     trLater("Temperature"),    0.0f, -1.0f, 1.0f, trLater("Cold to warm")},
        {"tint",            trLater("Tint"),           0.0f, -1.0f, 1.0f, trLater("Green to magenta")},
        {"contrast",        trLater("Contrast"),       1.0f,  0.0f, 2.0f, trLater("Around mid grey")},
        {"saturation",      trLater("Saturation"),     1.0f,  0.0f, 2.0f, trLater("0 is black and white")},
        {"antialias",       trLater("Smooth edges"),   1.0f,  0.0f, 1.0f, trLater("Smooths jagged outlines")},
        {"grain",           trLater("Grain"),          0.0f,  0.0f, 1.0f, trLater("Film grain")},
        {"vignette",        trLater("Vignette"),       0.2f,  0.0f, 1.0f, trLater("Darkens the corners")},
        {"aberration",      trLater("Aberration"),     0.0f,  0.0f, 1.0f, trLater("Colour fringes towards the edges")},
        {"occlusion",       trLater("Contact shade"),  0.6f,  0.0f, 2.0f, trLater("Darkens creases and contacts between objects")},
        {"occlusion_size",  trLater("Shade size"),     5.0f,  0.5f, 30.0f, trLater("Reach of the contact shade, in scene units")},
    };
    return settings;
}

const LookSetting* findLookSetting(const std::string& name) {
    const auto& all = lookSettings();
    const auto it = std::find_if(all.begin(), all.end(), [&](const LookSetting& s) { return name == s.name; });
    return it == all.end() ? nullptr : &*it;
}

const std::vector<Mood>& moods() {
    using V = Ogre::Vector3;
    static const std::vector<Mood> all = {
        {"neutre",        trLater("None"),         V(0, 0, 0),                 V(1, 1, 1),             V(1, 1, 1),             1.00f, 1.00f, 0.000f},
        {"nuit_froide",   trLater("Cold night"),   V(-0.004f, 0.004f, 0.026f), V(0.95f, 1.0f, 1.08f),  V(0.86f, 0.97f, 1.12f), 1.12f, 0.85f, 0.000f},
        {"aube",          trLater("Dawn"),         V(0.018f, 0.0f, 0.026f),    V(1.04f, 0.99f, 0.98f), V(1.10f, 0.98f, 0.84f), 0.98f, 1.04f, 0.014f},
        {"or_noir",       trLater("Black gold"),   V(0.0f, -0.003f, -0.008f),  V(1.05f, 0.98f, 0.85f), V(1.14f, 1.00f, 0.70f), 1.22f, 0.62f, 0.000f},
        {"neon",          trLater("Neon"),         V(0.012f, -0.008f, 0.038f), V(1.01f, 0.97f, 1.08f), V(1.05f, 0.97f, 1.08f), 1.15f, 1.30f, 0.000f},
        {"cathedrale",    trLater("Cathedral"),    V(0.0f, 0.002f, 0.010f),    V(1.00f, 0.99f, 0.97f), V(1.08f, 1.00f, 0.87f), 1.08f, 0.75f, 0.000f},
        {"acier",         trLater("Steel"),        V(0.0f, 0.005f, 0.011f),    V(0.98f, 1.00f, 1.03f), V(0.95f, 1.00f, 1.05f), 1.20f, 0.42f, 0.000f},
        {"braise",        trLater("Ember"),        V(0.018f, -0.003f, -0.010f), V(1.08f, 0.96f, 0.89f), V(1.14f, 0.95f, 0.72f), 1.16f, 1.10f, 0.000f},
        {"grand_fond",    trLater("Deep sea"),     V(-0.008f, 0.013f, 0.026f), V(0.90f, 1.03f, 1.06f), V(0.84f, 1.04f, 1.03f), 1.06f, 0.95f, 0.000f},
        {"pellicule",     trLater("Old film"),     V(0.012f, 0.010f, 0.016f),  V(1.02f, 1.00f, 0.96f), V(1.05f, 1.00f, 0.90f), 0.94f, 0.85f, 0.030f},
        {"noir_et_blanc", trLater("Black and white"), V(0, 0, 0),              V(1, 1, 1),             V(1, 1, 1),             1.22f, 0.00f, 0.000f},
        {"acide",         trLater("Acid"),         V(-0.008f, 0.018f, -0.012f), V(0.96f, 1.07f, 0.91f), V(1.05f, 1.12f, 0.72f), 1.20f, 1.38f, 0.000f},
        {"rose_poudre",   trLater("Powder pink"),  V(0.022f, 0.004f, 0.018f),  V(1.06f, 0.96f, 1.01f), V(1.09f, 0.95f, 1.00f), 0.94f, 0.90f, 0.018f},
    };
    return all;
}

Mood moodAt(float number) {
    const auto& all = moods();
    const float place = std::clamp(std::isfinite(number) ? number : 0.0f, 0.0f, static_cast<float>(all.size() - 1));
    const auto low = static_cast<size_t>(place);
    const auto& a = all[low];
    const auto& b = all[std::min(low + 1, all.size() - 1)];
    const float part = place - static_cast<float>(low);
    if (part == 0.0f) return a;
    const auto blend = [part](const auto& x, const auto& y) { return x + (y - x) * part; };
    return {a.id, a.label, blend(a.shadows, b.shadows), blend(a.mids, b.mids), blend(a.lights, b.lights),
            blend(a.contrast, b.contrast), blend(a.saturation, b.saturation), blend(a.fade, b.fade)};
}

int moodNumber(const std::string& id) {
    const auto& all = moods();
    for (size_t i = 0; i < all.size(); ++i)
        if (id == all[i].id) return static_cast<int>(i);
    return 0;
}

float Look::get(const std::string& name) const {
    const auto it = values.find(name);
    if (it != values.end()) return it->second;
    const auto* setting = findLookSetting(name);
    return setting ? setting->start : 0.0f;
}

nlohmann::json Look::toJson() const {
    auto block = nlohmann::json::object();
    for (const auto& [name, value] : values) {
        // Une ambiance exacte s'écrit par son nom, qui survit à un ajout dans la liste.
        if (name == "mood" && value == std::floor(value)) block["grade"] = moodAt(value).id;
        else block[name] = value;
    }
    if (!table.empty()) block["table"] = table;
    return block;
}

Look Look::fromJson(const nlohmann::json& block) {
    Look look;
    if (!block.is_object()) return look;
    for (const auto& setting : lookSettings()) {
        const auto it = block.find(setting.name);
        if (it != block.end() && it->is_number()) look.values[setting.name] = std::clamp(it->get<float>(), setting.low, setting.high);
    }
    if (const auto it = block.find("grade"); it != block.end() && it->is_string()) look.values["mood"] = static_cast<float>(moodNumber(it->get<std::string>()));
    if (const auto it = block.find("table"); it != block.end() && it->is_string()) look.table = it->get<std::string>();
    return look;
}

} // namespace bbfx
