#include "PictureLightsNode.h"
#include "../../core/Animator.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/Picture.h"

#include <OgreMath.h>
#include <OgreTexture.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace bbfx {

enum Projection { Front, Top, Side, Each };
enum Fit { Cover, Contain, Stretch };
enum Beyond { Dark, Untouched, Repeat, Mirror };

PictureLightsNode::PictureLightsNode(const std::string& name) : AnimationNode(name) {
    NodeSettings(*this, mSpec)
        .link("picture", "Any picture of BBFx: a video, a text, a fluid, a noise, a drawing, the camera…")
        .choice("reads", "Reads", "picture", {"picture", "scene"}, "Scene: the image of the show itself, one frame late")
        .number("level", "Level", 1.0f, 0.0f, 2.0f, "Weight of this layer; above 1, its light grows")
        .choice("blend", "Blend", "multiply", light::blendNames(), "How this layer covers what is already on the fixtures")
        .choice("projection", "Projection", "front", {"front", "top", "side", "each"}, "The way the picture falls on the fixtures. Each: every fixture shows the whole picture")
        .choice("fit", "Fit", "cover", {"cover", "contain", "stretch"}, "Cover and contain keep the proportions of the picture")
        .choice("beyond", "Beyond the picture", "dark", {"dark", "untouched", "repeat", "mirror"}, "What the cells outside the picture show")
        .number("scale", "Scale", 1.0f, 0.05f, 8.0f, "Size of the picture")
        .number("shift.x", "Shift across", 0.0f, -2.0f, 2.0f, "1 is the width of the picture")
        .number("shift.y", "Shift up", 0.0f, -2.0f, 2.0f, "1 is the height of the picture")
        .number("scroll.x", "Scroll across", 0.0f, -2.0f, 2.0f, "Widths of the picture per beat; pick Repeat or Mirror")
        .number("scroll.y", "Scroll up", 0.0f, -2.0f, 2.0f, "Heights of the picture per beat; pick Repeat or Mirror")
        .number("turn", "Turn", 0.0f, -360.0f, 360.0f, "Degrees")
        .number("spin", "Spin", 0.0f, -2.0f, 2.0f, "Turns per beat")
        .number("soft", "Softness", 0.0f, 0.0f, 1.0f, "Melts the details: large moving colors remain")
        .number("contrast", "Contrast", 1.0f, 0.0f, 4.0f, "Above 1, the dark parts go out")
        .number("saturation", "Saturation", 1.0f, 0.0f, 3.0f)
        .choice("takes", "Takes", "colors", {"colors", "brightness"}, "Brightness: the picture lights the cells and leaves them their color");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("light"));
    setPortTooltip("light", "Link it to the Light input of the fixtures.");
}

float PictureLightsNode::in(const char* name) const {
    const float value = valueOf(*this, name);
    return std::isfinite(value) ? value : 0.0f;
}

int PictureLightsNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    return static_cast<int>(std::max<std::ptrdiff_t>(std::ranges::find(param->choices, param->stringVal) - param->choices.begin(), 0));
}

void PictureLightsNode::restartAt(double) {
    for (auto* pace : {&mAcross, &mDown, &mSpin}) pace->restart();
    mPicture.forget();
    mRounds = 0;
}

void PictureLightsNode::cleanup() { mPicture.release(); }

Ogre::TexturePtr PictureLightsNode::source(bool& seeThrough) {
    const auto wanted = linkedPicture(*this, "picture");
    mLinked = !wanted.empty();
    if (wanted.empty()) mShown.clear();
    else Preload::instance().follow(mShown, wanted);
    const auto texture = pictureTexture(mShown);
    seeThrough = linkedSeeThrough(*this, "picture");
    return texture && texture->getTextureType() == Ogre::TEX_TYPE_2D ? texture : nullptr;
}

bool PictureLightsNode::readsShow() const { return isEnabled() && pick("reads") == 1 && Animator::instance() && mFrame == Animator::instance()->getFrame(); }

void PictureLightsNode::readShown(const Ogre::TexturePtr& shown) {
    // Au départ d'un export, la première image est encore celle du direct : noir.
    if (shown && mRounds > 1) ask(shown, false);
}

void PictureLightsNode::update() {
    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    mSlid = {in("shift.x") + static_cast<float>(std::fmod(mAcross.at(beat, std::clamp(in("scroll.x"), -64.0f, 64.0f)), 2048.0)),
             in("shift.y") + static_cast<float>(std::fmod(mDown.at(beat, std::clamp(in("scroll.y"), -64.0f, 64.0f)), 2048.0))};
    mTurn = static_cast<float>(std::fmod(mSpin.at(beat, std::clamp(in("spin"), -64.0f, 64.0f), true) + in("turn") / 360.0, 1.0)) * Ogre::Math::TWO_PI;
    ++mRounds;
    // Rallumé, ou de retour dans une scène réveillée : l'image d'avant l'arrêt ne se remontre pas.
    if (const auto frame = Animator::instance() ? Animator::instance()->getFrame() : 0ul; std::exchange(mFrame, frame) + 1 < frame) mPicture.forget();
    mGroup.gather(*this);
    mPicture.collect();
    if (pick("reads") == 1) {
        mLinked = true;
        return;                 // l'image du spectacle est demandée sitôt dessinée, par `readShown`
    }
    bool seeThrough = false;
    const auto from = source(seeThrough);
    if (!from) return mPicture.forget();
    ask(from, seeThrough);
}

void PictureLightsNode::ask(const Ogre::TexturePtr& from, bool seeThrough) {
    const auto width = static_cast<int>(from->getWidth()), height = static_cast<int>(from->getHeight());
    // Une case par cellule, au plus près : la puissance de deux au-dessus.
    const int projection = pick("projection");
    int cells[2] = {96, 96};
    if (!mGroup.isEmpty()) {
        const Ogre::Vector3 span = mGroup.high() - mGroup.low(), step = mGroup.step();
        const int across = projection == Side ? 2 : 0, down = projection == Top ? 2 : 1;
        const auto count = [&](int axis) { return std::clamp(span[axis] / std::max(step[axis], 1e-3f), 1.0f, 4096.0f); };
        const float aspect = static_cast<float>(width) / static_cast<float>(height), wide = std::max(span[across], 1e-3f), tall = std::max(span[down], 1e-3f);
        if (projection == Each) { cells[0] = mGroup.columns(); cells[1] = mGroup.rows(); }
        else { cells[0] = static_cast<int>(std::ceil(count(across))); cells[1] = static_cast<int>(std::ceil(count(down))); }
        // L'image dépasse le parc du côté où elle le couvre : elle garde là des cases de la même taille.
        if (const int fit = pick("fit"); fit != Stretch) {
            const float shape = projection == Each ? static_cast<float>(cells[0]) / static_cast<float>(cells[1]) : wide / tall;
            const bool byWidth = (aspect < shape) == (fit == Cover);
            if (byWidth) cells[1] = static_cast<int>(std::ceil(std::min(static_cast<float>(cells[1]) * shape / aspect, 4096.0f)));
            else cells[0] = static_cast<int>(std::ceil(std::min(static_cast<float>(cells[0]) * aspect / shape, 4096.0f)));
        }
    }
    const float scale = std::max(in("scale"), 0.01f);
    const auto size = [&](int count, int own) {
        const auto wanted = static_cast<unsigned>(std::clamp(static_cast<float>(count) * scale, 4.0f, 256.0f));
        return std::max(static_cast<int>(std::min(std::bit_ceil(wanted), std::bit_ceil(static_cast<unsigned>(std::max(own, 1))))), 1);
    };
    mPicture.ask(from, size(cells[0], width), size(cells[1], height), seeThrough, std::clamp(in("soft"), 0.0f, 1.0f));
}

void PictureLightsNode::paint(const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint) {
    if (!isEnabled() || !mLinked || sites.empty() || paint.size() < sites.size()) return;
    const float level = std::max(in("level"), 0.0f), strength = std::min(level, 1.0f), light = std::max(level, 1.0f) / 255.0f;
    if (strength <= 0.0f) return;
    const auto& points = mPicture.getPoints();
    if (points.empty()) {               // l'image arrive : le noir d'ici là, plutôt qu'un éclair
        for (auto& cell : paint) light::blend(pick("blend"), strength, light::CellPaint{Ogre::Vector3(1.0f), 0.0f}, cell);
        return;
    }
    mGroup.enter(sites);
    if (mGroup.isEmpty()) return;

    const int pointsWide = mPicture.getWidth(), pointsHigh = mPicture.getHeight();
    const float aspect = mPicture.getAspect();
    const int projection = pick("projection"), fit = pick("fit"), beyond = pick("beyond"), blend = pick("blend");
    const auto& first = sites.front();
    // Le plan où tombe l'image : son axe en largeur, son axe en hauteur, son milieu et son étendue.
    Ogre::Vector3 across = Ogre::Vector3::UNIT_X, up = Ogre::Vector3::UNIT_Y;
    if (projection == Top) up = Ogre::Vector3::NEGATIVE_UNIT_Z;
    if (projection == Side) across = Ogre::Vector3::NEGATIVE_UNIT_Z;
    const Ogre::Vector3 span = mGroup.high() - mGroup.low(), middle = (mGroup.high() + mGroup.low()) * 0.5f;
    float wide = std::abs(across.dotProduct(span)), tall = std::abs(up.dotProduct(span));
    if (projection == Each) { wide = static_cast<float>(std::max(first.columns, 1)); tall = static_cast<float>(std::max(first.rows, 1)); }
    wide = std::max(wide, 1e-3f);
    tall = std::max(tall, 1e-3f);
    if (fit != Stretch) {
        const float high = fit == Cover ? std::max(tall, wide / aspect) : std::min(tall, wide / aspect);
        wide = high * aspect;
        tall = high;
    }
    const float scale = std::max(in("scale"), 0.01f), cosine = std::cos(mTurn), sine = std::sin(mTurn);
    // De la place à l'image : u vers la droite, v vers le bas.
    const Ogre::Vector3 toU = (across * cosine + up * sine) / (wide * scale), toV = (across * sine - up * cosine) / (tall * scale);
    const float fromU = 0.5f - mSlid.x - (projection == Each ? 0.0f : toU.dotProduct(middle)), fromV = 0.5f + mSlid.y - (projection == Each ? 0.0f : toV.dotProduct(middle));
    const float ux = toU.x, uy = toU.y, uz = toU.z, vx = toV.x, vy = toV.y, vz = toV.z;
    const float contrast = std::max(in("contrast"), 0.0f), saturation = std::max(in("saturation"), 0.0f);
    const bool adjusted = contrast != 1.0f || saturation != 1.0f, brightness = pick("takes") == 1;
    const auto down = [](float v) { const int whole = static_cast<int>(v); return whole - (v < static_cast<float>(whole)); };
    const auto turned = [&](float& v) {         // rend faux hors de l'image
        if (beyond == Repeat) v -= static_cast<float>(down(v));
        else if (beyond == Mirror) v = std::abs(v - 2.0f * static_cast<float>(down(v * 0.5f + 0.5f)));
        return v >= 0.0f && v <= 1.0f;
    };
    const auto held = [&](int i, int count) { return i < 0 ? (beyond == Repeat ? count - 1 : 0) : i >= count ? (beyond == Repeat ? 0 : count - 1) : i; };
    // Une image étroite se répète parfois plusieurs fois sur une cellule : ses bornes tiennent dans de grands nombres.
    constexpr float kFar = 1e6f;
    const int stride = pointsWide * 4, columns = std::max(first.columns, 1);
    const float midColumn = 0.5f * static_cast<float>(columns - 1), midRow = 0.5f * static_cast<float>(std::max(first.rows, 1) - 1);
    const light::CellPaint nothing{Ogre::Vector3(1.0f), 0.0f};
    for (std::size_t i = 0; i < sites.size(); ++i) {
        const auto& site = sites[i];
        float x = site.place.x, y = site.place.y, z = site.place.z;
        if (projection == Each) {
            const int row = site.cell / columns;
            x = static_cast<float>(site.cell - row * columns) - midColumn;
            y = midRow - static_cast<float>(row);
            z = 0.0f;
        }
        float u = std::clamp(x * ux + y * uy + z * uz + fromU, -kFar, kFar), v = std::clamp(x * vx + y * vy + z * vz + fromV, -kFar, kFar);
        const bool inside = turned(u) & turned(v);
        if (!inside) {
            if (beyond == Dark) light::blend(blend, strength, &nothing, &paint[i], 1);
            continue;
        }
        const float px = u * static_cast<float>(pointsWide) - 0.5f, py = v * static_cast<float>(pointsHigh) - 0.5f;
        const int left = down(px), top = down(py);
        const float fx = px - static_cast<float>(left), fy = py - static_cast<float>(top);
        const int l = held(left, pointsWide) * 4, r = held(left + 1, pointsWide) * 4;
        const auto* high = &points[static_cast<std::size_t>(held(top, pointsHigh) * stride)];
        const auto* low = &points[static_cast<std::size_t>(held(top + 1, pointsHigh) * stride)];
        const float a = (1.0f - fx) * (1.0f - fy), b = fx * (1.0f - fy), c = (1.0f - fx) * fy, d = fx * fy;
        const auto read = [&](int k) { return a * static_cast<float>(high[l + k]) + b * static_cast<float>(high[r + k]) + c * static_cast<float>(low[l + k]) + d * static_cast<float>(low[r + k]); };
        float red = read(0), green = read(1), blue = read(2);
        const float seen = read(3) / 255.0f;
        if (adjusted || brightness) {
            const float gray = red * 0.2126f + green * 0.7152f + blue * 0.0722f, middleGray = 127.5f * seen;
            const auto adjust = [&](float one) { return std::clamp((gray + (one - gray) * saturation - middleGray) * contrast + middleGray, 0.0f, 255.0f * seen); };
            if (adjusted) { red = adjust(red); green = adjust(green); blue = adjust(blue); }
            if (brightness) red = green = blue = red * 0.2126f + green * 0.7152f + blue * 0.0722f;
        }
        // Les couleurs sont déjà multipliées par ce qu'on en voit.
        light::CellPaint shown;
        const float whole = seen >= 0.999f ? 1.0f : seen > 0.002f ? 1.0f / seen : 0.0f;
        shown.color.x = red * whole;
        shown.color.y = green * whole;
        shown.color.z = blue * whole;
        shown.level = light;
        light::blend(blend, whole == 1.0f ? strength : strength * seen, &shown, &paint[i], 1);
    }
}

} // namespace bbfx
