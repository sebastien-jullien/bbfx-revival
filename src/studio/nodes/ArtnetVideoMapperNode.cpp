#include "ArtnetVideoMapperNode.h"
#include "ArtnetOutputNode.h"
#include "../../core/Preload.h"
#include "../../fx/Picture.h"
#include "../../light/Desk.h"
#include "../../light/DmxUniverses.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bbfx {

enum Layout { Rows, Columns, SnakeRows, SnakeColumns, Matrix };
enum Format { RGB, RGBW, BGR };

ArtnetVideoMapperNode::ArtnetVideoMapperNode(const std::string& name) : AnimationNode(name) {
    NodeSettings(*this, mSpec)
        .text("target_ip", "Target IP", "", "Address of the box. Empty: universes of the project, sent where the Lights panel says")
        .count("start_universe", "Start Universe", 1, 0, 32767, "With an address, the first universe of the box, from 0; without one, of the project, from 1")
        .count("start_channel", "First channel", 1, 1, 512, "Channel of the first LED in the first universe; the next ones start at 1")
        .choice("pixel_layout", "Pixel Layout", "linear_horizontal", {"linear_horizontal", "linear_vertical", "serpentine_horizontal", "serpentine_vertical", "matrix"},
            "The way the cable runs from the first LED to the last; Matrix is the same as Linear horizontal")
        .count("pixel_count_x", "Pixels X", 16, 1, 512)
        .count("pixel_count_y", "Pixels Y", 1, 1, 512)
        .choice("pixel_format", "Pixel Format", "RGB", {"RGB", "RGBW", "BGR"})
        .choice("white", "White of the LED", "shared", {"shared", "brightest"},
            "Shared: the white LED takes what the three colors have in common, and they give it away. Brightest: the white LED adds itself to the three colors, as before 3.9");
    ParamDef gamma;
    gamma.name = "gamma";
    gamma.label = "Gamma";
    gamma.floatVal = 2.2f;
    gamma.minVal = 0.5f;
    gamma.maxVal = 3.0f;
    mSpec.addParam(gamma);
    NodeSettings(*this, mSpec)
        .count("readback_rate_hz", "Readback Rate (Hz)", 30, 1, 60, "How many times per second the picture is read")
        .link("source_texture", "Any picture of BBFx: a video, a text, a fluid, a noise, the camera…");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("packet_count"));
    setPortTooltip("packet_count", "How many universes this wall fills.");
}

int ArtnetVideoMapperNode::whole(const char* name, int low, int high) const { return std::clamp(mSpec.getParam(name)->intVal, low, high); }

int ArtnetVideoMapperNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    const auto at = std::ranges::find(param->choices, param->stringVal);
    return at == param->choices.end() ? 0 : static_cast<int>(at - param->choices.begin());
}

ArtnetVideoMapperNode::Wall ArtnetVideoMapperNode::wall() const {
    return {whole("pixel_count_x", 1, 512), whole("pixel_count_y", 1, 512), pick("pixel_layout"), pick("pixel_format"), whole("start_channel", 1, 512),
            pick("white") == 1, std::clamp(mSpec.getParam("gamma")->floatVal, 0.5f, 3.0f)};
}

void ArtnetVideoMapperNode::_setSourcePixels(const std::vector<std::uint8_t>& rgb) {
    mSource = rgb;
    mTaught = true;
    mWall = {};
}

void ArtnetVideoMapperNode::restartAt(double) {
    mSmall.forget();
    mDue = 0.0;
    if (!mTaught) mSource.clear();
    mWall = {};
}

void ArtnetVideoMapperNode::cleanup() {
    mSmall.release();
    mShown.clear();
}

/// Suit l'image reliée. Vrai si les points ont changé.
bool ArtnetVideoMapperNode::look(const Wall& wall) {
    const auto wanted = linkedPicture(*this, "source_texture");
    if (wanted.empty()) {                               // déliée, éteinte ou sans image : les LED s'éteignent
        mShown.clear();
        mSmall.forget();
        return !mTaught && !std::exchange(mSource, {}).empty();
    }
    mTaught = false;
    Preload::instance().follow(mShown, wanted);
    const double now = static_cast<double>(SDL_GetTicksNS()) * 1e-9, period = 1.0 / whole("readback_rate_hz", 1, 60);
    if (now >= mDue - 0.004 || Preload::instance().isAtOnce()) {        // une image de retard au plus, jamais de rattrapage
        mDue = std::max(mDue + period, now);
        mSmall.ask(pictureTexture(mShown), wall.wide, wall.high);
    }
    // Une grille changée entre-temps attend la lecture faite à sa taille.
    if (!mSmall.collect() || mSmall.getWidth() != wall.wide || mSmall.getHeight() != wall.high) return false;
    mSource = mSmall.getColors();
    return true;
}

std::vector<std::vector<std::uint8_t>> ArtnetVideoMapperNode::processToUniverses() {
    const auto wall = this->wall();
    // La correction d'abord : c'est la lumière qui se partage entre les couleurs et le blanc, pas les valeurs de l'image.
    std::array<std::uint8_t, 256> corrected;
    for (std::size_t i = 0; i < corrected.size(); ++i)
        corrected[i] = std::abs(wall.gamma - 1.0f) < 1e-3f ? static_cast<std::uint8_t>(i) : static_cast<std::uint8_t>(std::pow(static_cast<float>(i) / 255.0f, wall.gamma) * 255.0f);

    const auto wide = static_cast<std::size_t>(wall.wide), high = static_cast<std::size_t>(wall.high), each = wall.format == RGBW ? std::size_t{4} : std::size_t{3};
    const auto count = std::min(wide * high, mSource.size() / 3);
    mOrdered.assign(count * each, 0);
    for (std::size_t i = 0; i < count; ++i) {
        const bool columns = wall.layout == Columns || wall.layout == SnakeColumns, snake = wall.layout == SnakeRows || wall.layout == SnakeColumns;
        const auto run = columns ? high : wide, line = i / run;
        const auto along = snake && line % 2 == 1 ? run - 1 - i % run : i % run;
        const auto from = (columns ? along * wide + line : line * wide + along) * 3;
        if (from + 2 >= mSource.size()) continue;
        std::uint8_t r = corrected[mSource[from]], g = corrected[mSource[from + 1]], b = corrected[mSource[from + 2]];
        auto* out = &mOrdered[i * each];
        if (wall.format == RGBW) {
            out[3] = wall.brightest ? std::max({r, g, b}) : std::min({r, g, b});
            if (!wall.brightest) for (auto* color : {&r, &g, &b}) *color = static_cast<std::uint8_t>(*color - out[3]);
        } else if (wall.format == BGR) std::swap(r, b);
        out[0] = r;
        out[1] = g;
        out[2] = b;
    }

    std::vector<std::vector<std::uint8_t>> universes;
    for (std::size_t at = 0; at < mOrdered.size();) {
        const auto start = universes.empty() ? static_cast<std::size_t>(wall.first - 1) : 0;
        const auto room = std::min((512 - start) / each * each, mOrdered.size() - at);
        universes.emplace_back(mOrdered.begin() + static_cast<std::ptrdiff_t>(at), mOrdered.begin() + static_cast<std::ptrdiff_t>(at + room));
        at += room;                                     // rien ne tient après le dernier canal : le premier univers reste vide
    }
    return universes;
}

void ArtnetVideoMapperNode::update() {
    const auto wall = this->wall();
    if (look(wall) || wall != mWall) {
        mWall = wall;
        mUniverses = processToUniverses();
    }
    mOutputs.at("packet_count")->setValue(static_cast<float>(mUniverses.size()));

    std::string problem;
    const auto& address = mSpec.getParam("target_ip")->stringVal;
    const int first = whole("start_universe", 0, 32767);
    auto& universes = light::DmxUniverses::instance();
    const float share = light::DmxUniverses::sceneShare();
    universeAt(address, first, problem);        // même sans image, une adresse où rien ne peut partir se dit
    for (std::size_t i = 0; i < mUniverses.size() && problem.empty(); ++i) {
        if (const int page = universeAt(address, first + static_cast<int>(i), problem))
            universes.writeRaw(mName, page, i ? 1 : wall.first, mUniverses[i].data(), static_cast<int>(mUniverses[i].size()), true, share);
    }
    setErrorText(problem.empty() ? light::Desk::instance().whyClosed() : problem);
}

} // namespace bbfx
