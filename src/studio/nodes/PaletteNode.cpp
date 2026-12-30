#include "PaletteNode.h"
#include "../../core/NodeSettings.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace bbfx {

namespace {

using Three = std::array<std::array<float, 3>, 3>;     // la principale, son contraste, le fond
struct Palette { const char* name; Three colors; };

const Palette kPalettes[] = {
    {"ice",     {{{0.35f, 0.78f, 1.00f}, {0.95f, 0.98f, 1.00f}, {0.010f, 0.030f, 0.070f}}}},
    {"ember",   {{{1.00f, 0.36f, 0.06f}, {1.00f, 0.80f, 0.35f}, {0.060f, 0.012f, 0.004f}}}},
    {"neon",    {{{0.05f, 0.90f, 1.00f}, {1.00f, 0.10f, 0.62f}, {0.020f, 0.006f, 0.060f}}}},
    {"gold",    {{{1.00f, 0.74f, 0.28f}, {1.00f, 0.95f, 0.82f}, {0.045f, 0.026f, 0.008f}}}},
    {"violet",  {{{0.55f, 0.22f, 1.00f}, {1.00f, 0.55f, 0.95f}, {0.026f, 0.008f, 0.070f}}}},
    {"acid",    {{{0.62f, 1.00f, 0.08f}, {0.08f, 1.00f, 0.75f}, {0.010f, 0.036f, 0.010f}}}},
    {"sunset",  {{{1.00f, 0.32f, 0.22f}, {0.62f, 0.20f, 0.95f}, {0.060f, 0.012f, 0.046f}}}},
    {"ocean",   {{{0.05f, 0.45f, 0.95f}, {0.20f, 1.00f, 0.82f}, {0.004f, 0.022f, 0.060f}}}},
    {"rose",    {{{1.00f, 0.42f, 0.58f}, {1.00f, 0.86f, 0.80f}, {0.060f, 0.014f, 0.030f}}}},
    {"blood",   {{{1.00f, 0.05f, 0.05f}, {1.00f, 0.92f, 0.88f}, {0.050f, 0.002f, 0.004f}}}},
    {"forest",  {{{0.18f, 0.85f, 0.35f}, {0.95f, 0.90f, 0.40f}, {0.004f, 0.032f, 0.014f}}}},
    {"aurora",  {{{0.15f, 1.00f, 0.60f}, {0.50f, 0.32f, 1.00f}, {0.004f, 0.026f, 0.040f}}}},
    {"copper",  {{{1.00f, 0.50f, 0.26f}, {0.25f, 0.85f, 0.80f}, {0.036f, 0.016f, 0.012f}}}},
    {"candy",   {{{1.00f, 0.35f, 0.75f}, {0.40f, 0.85f, 1.00f}, {0.044f, 0.012f, 0.050f}}}},
    {"steel",   {{{0.62f, 0.70f, 0.80f}, {1.00f, 0.62f, 0.30f}, {0.016f, 0.020f, 0.028f}}}},
    {"white",   {{{1.00f, 1.00f, 1.00f}, {0.55f, 0.55f, 0.58f}, {0.012f, 0.012f, 0.014f}}}},
    // Trois couleurs franches, pour le graphisme à plat : les quatre premières ont un fond clair.
    {"paper",   {{{0.05f, 0.05f, 0.06f}, {0.90f, 0.07f, 0.10f}, {0.98f, 0.98f, 0.97f}}}},
    {"poster",  {{{0.88f, 0.16f, 0.10f}, {0.07f, 0.13f, 0.27f}, {0.96f, 0.91f, 0.80f}}}},
    {"print",   {{{0.00f, 0.60f, 0.85f}, {0.92f, 0.00f, 0.50f}, {1.00f, 0.95f, 0.10f}}}},
    {"peach",   {{{0.12f, 0.20f, 0.62f}, {1.00f, 0.36f, 0.28f}, {1.00f, 0.85f, 0.78f}}}},
    {"chess",   {{{1.00f, 1.00f, 1.00f}, {0.93f, 0.08f, 0.12f}, {0.00f, 0.00f, 0.00f}}}},
    {"signal",  {{{1.00f, 0.84f, 0.00f}, {1.00f, 1.00f, 1.00f}, {0.05f, 0.05f, 0.05f}}}},
    {"cobalt",  {{{1.00f, 1.00f, 1.00f}, {1.00f, 0.48f, 0.12f}, {0.04f, 0.16f, 0.66f}}}},
    {"scarlet", {{{1.00f, 0.93f, 0.86f}, {0.08f, 0.02f, 0.03f}, {0.84f, 0.05f, 0.09f}}}},
};

const char* const kVariants[4] = {"first_set", "second_set", "third_set", "fourth_set"};
const char* const kColors[3] = {"main", "accent", "deep"};
const char* const kParts[3] = {".r", ".g", ".b"};

const Three& colorsOf(const std::string& name) {
    const auto found = std::find_if(std::begin(kPalettes), std::end(kPalettes), [&](const Palette& p) { return name == p.name; });
    return found == std::end(kPalettes) ? kPalettes[0].colors : found->colors;
}

} // namespace

PaletteNode::PaletteNode(const std::string& name) : AnimationNode(name) {
    std::vector<std::string> names;
    for (const auto& palette : kPalettes) names.push_back(palette.name);
    NodeSettings(*this, mSpec)
        .number("place", "Place", 0.0f, 0.0f, 1.0f, "Goes through the four sets. Between two sets the colors mix")
        .choice(kVariants[0], "Set 1", "ice", names)
        .choice(kVariants[1], "Set 2", "ember", names)
        .choice(kVariants[2], "Set 3", "neon", names)
        .choice(kVariants[3], "Set 4", "gold", names);
    setParamSpec(&mSpec);
    for (const char* color : kColors)
        for (const char* part : kParts) addOutput(new AnimationPort(std::string(color) + part));
    setPortTooltip("main.r", "The main color of the set");
    setPortTooltip("accent.r", "The color that stands out against it");
    setPortTooltip("deep.r", "Its dark, for the background and the mist");
}

void PaletteNode::update() {
    // Chaque jeu tient un quart de la course ; le mélange n'occupe que le passage de l'un à l'autre.
    const float at = std::clamp(valueOf(*this, "place"), 0.0f, 1.0f) * 3.0f;
    const int from = std::min(static_cast<int>(at), 2);
    const float t = std::clamp((at - static_cast<float>(from) - 0.25f) * 2.0f, 0.0f, 1.0f), mix = t * t * (3.0f - 2.0f * t);
    const auto& a = colorsOf(mSpec.getParam(kVariants[from])->stringVal);
    const auto& b = colorsOf(mSpec.getParam(kVariants[from + 1])->stringVal);
    for (std::size_t i = 0; i < 3; ++i) {
        const std::string name = kColors[i];
        for (std::size_t c = 0; c < 3; ++c) mOutputs.at(name + kParts[c])->setValue(a[i][c] * (1.0f - mix) + b[i][c] * mix);
    }
}

} // namespace bbfx
