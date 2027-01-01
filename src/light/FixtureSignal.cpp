#include "FixtureSignal.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace bbfx::light {

namespace {

/// Lumière des lampes blanches chaudes et ambre d'un appareil à plusieurs couleurs.
const Ogre::Vector3 kWarm(1.0f, 0.485f, 0.148f), kAmber(1.0f, 0.268f, 0.0f);
constexpr float kPlainStrobe = 25.0f;                   ///< éclats par seconde au bout d'un canal sans plages
constexpr float kPlainTurn = 2.0f;                      ///< tours par seconde au bout d'un canal sans plages

float most(const Ogre::Vector3& c) { return std::max({c.x, c.y, c.z}); }
Ogre::Vector3 pure(const Ogre::Vector3& c) { const float m = most(c); return m > 1e-5f ? c / m : Ogre::Vector3::UNIT_SCALE; }
float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

const Range* rangeFor(const Channel& channel, const char* is) {
    for (const auto& range : channel.ranges) if (range.is == is) return &range;
    return nullptr;
}
const Range* rangeAt(const Channel& channel, int byte) {
    for (const auto& range : channel.ranges) if (byte >= range.from && byte <= range.to) return &range;
    return nullptr;
}
float middle(const Range& range) { return static_cast<float>((range.from + range.to) / 2) / 255.0f; }
/// Place d'une valeur dans la plage de cette sorte qui la contient, sinon au bout de la plus proche.
float inside(const Channel& channel, std::initializer_list<const char*> kinds, float wanted, float otherwise) {
    const Range* best = nullptr;
    float gap = 1e9f;
    for (const auto& range : channel.ranges) {
        if (std::none_of(kinds.begin(), kinds.end(), [&](const char* is) { return range.is == is; })) continue;
        const float low = std::min(range.low, range.high), high = std::max(range.low, range.high);
        const float far = wanted < low ? low - wanted : wanted > high ? wanted - high : 0.0f;
        if (far < gap) { gap = far; best = &range; }
    }
    if (!best) return otherwise;
    const float span = best->high - best->low;
    const float part = std::abs(span) > 1e-6f ? unit((wanted - best->low) / span) : 0.0f;
    return std::round(static_cast<float>(best->from) + part * static_cast<float>(best->to - best->from)) / 255.0f;
}
float read(const Range& range, int byte) {
    const float part = range.to > range.from ? static_cast<float>(byte - range.from) / static_cast<float>(range.to - range.from) : 0.0f;
    return range.low + (range.high - range.low) * part;
}
int restOf(const Channel& channel) { return static_cast<int>(channel.rest * 255.0f + 0.5f); }
bool isFlashing(const Range& range) { return range.is == "flashes" || range.is == "pulses" || range.is == "random"; }
/// L'octet qui fait clignoter à `wanted` éclats par seconde au plus, et ce qu'il donne : un arrondi ne dépasse pas la demande. Vide :
/// l'appareil ne sait pas aller si lentement.
struct Pulse { float value, rate; };
std::optional<Pulse> pulseFor(const Channel& channel, float wanted) {
    if (wanted <= 0.0f) return std::nullopt;
    if (channel.ranges.empty()) {
        const float byte = std::max(std::floor(unit(wanted / kPlainStrobe) * 255.0f + 0.01f), 1.0f);
        return Pulse{byte / 255.0f, byte / 255.0f * kPlainStrobe};
    }
    const bool plain = rangeFor(channel, "flashes") != nullptr;
    const int still = rangeFor(channel, "open") ? -1 : restOf(channel);     // sans place ouverte, le repos veut dire « aucun éclat »
    std::optional<Pulse> best;
    for (const auto& range : channel.ranges) {
        if (plain ? range.is != "flashes" : range.is != "pulses" && range.is != "random") continue;
        const float span = range.high - range.low, count = static_cast<float>(range.to - range.from), most = wanted + 0.01f;
        const int slower = span < 0.0f ? 1 : -1;        // de quel côté l'appareil ralentit
        int byte = range.from;
        if (std::abs(span) > 1e-6f) {
            const float place = (most - range.low) / span * count;
            byte += static_cast<int>(std::clamp(span > 0.0f ? std::floor(place) : std::ceil(place), -1.0f, count + 1.0f));
            byte = span > 0.0f ? std::min(byte, range.to) : std::max(byte, range.from);
        }
        const auto fits = [&](int at) { return at >= range.from && at <= range.to && at != still && rangeAt(channel, at) == &range && read(range, at) > 0.0f; };
        // Tombé sur l'octet du repos, ou sur celui que la place d'avant finit : celui d'à côté, plus lent ; à défaut l'autre, un pas plus vite.
        if (byte == still || rangeAt(channel, byte) != &range) byte = fits(byte + slower) ? byte + slower : byte - slower;
        if (!fits(byte)) continue;
        if (const float rate = read(range, byte); rate <= wanted + 0.1f && (!best || rate > best->rate)) best = Pulse{static_cast<float>(byte) / 255.0f, rate};
    }
    return best;
}
/// Une rotation : un angle tenu, puis des plages dans un sens et dans l'autre.
float turnValue(const Channel& channel, float turns, float angle) {
    if (channel.ranges.empty()) return unit(0.5f + turns / kPlainTurn * 0.5f);
    if (std::abs(turns) >= 1e-4f) return inside(channel, {"turn"}, turns, channel.rest);
    if (rangeFor(channel, "value")) return inside(channel, {"value"}, angle, channel.rest);
    const auto* stop = rangeFor(channel, "stop");
    return stop ? middle(*stop) : channel.rest;
}
void turnRead(const Channel& channel, float value, int byte, float& turns, float& angle) {
    if (channel.ranges.empty()) { turns = std::abs(value - 0.5f) < 0.004f ? 0.0f : (value - 0.5f) * 2.0f * kPlainTurn; return; }
    if (const auto* range = rangeAt(channel, byte)) {
        if (range->is == "turn") turns = read(*range, byte);
        else if (range->is == "value") angle = read(*range, byte);
    }
}
/// La place qui éteint un obturateur. S'il n'en a pas d'« ouverte », ce qui est écrit « fermé » veut dire « sans éclat ».
const Range* shutOf(const Channel& channel) { return rangeFor(channel, "open") ? rangeFor(channel, "closed") : nullptr; }
/// Les places d'un prisme. Sans place « ouverte » écrite, celle du repos en tient lieu quand il y en a d'autres.
std::vector<const Range*> prismsOf(const Channel& channel) {
    std::vector<const Range*> out;
    for (const auto& range : channel.ranges) if (range.is == "value") out.push_back(&range);
    if (out.size() > 1 && !rangeFor(channel, "open")) std::erase(out, rangeAt(channel, restOf(channel)));
    return out;
}

} // namespace

float lightFor(float shown) {
    constexpr int kSteps = 1024;
    static const auto table = [] {
        std::array<float, kSteps + 2> t{};
        for (std::size_t i = 0; i < t.size(); ++i) t[i] = std::pow(static_cast<float>(i) / kSteps, 2.2f);
        return t;
    }();
    if (shown >= 1.0f) return shown == 1.0f ? 1.0f : std::pow(shown, 2.2f);
    const float x = std::max(shown, 0.0f) * kSteps;
    const auto at = static_cast<std::size_t>(x);
    return table[at] + (table[at + 1] - table[at]) * (x - static_cast<float>(at));
}
float shownFor(float light) { return light <= 0.0f ? 0.0f : light == 1.0f ? 1.0f : std::pow(light, 1.0f / 2.2f); }

Ogre::Vector3 whiteOf(float kelvin) {
    // Courbe usuelle d'un corps noir, ramenée au blanc de l'écran.
    const auto raw = [](float k) {
        const float t = std::clamp(k, 1000.0f, 20000.0f) / 100.0f;
        const float red = t <= 66.0f ? 255.0f : 329.698727f * std::pow(t - 60.0f, -0.1332047592f);
        const float green = t <= 66.0f ? 99.4708025861f * std::log(t) - 161.1195681661f : 288.1221695283f * std::pow(t - 60.0f, -0.0755148492f);
        const float blue = t >= 66.0f ? 255.0f : t <= 19.0f ? 0.0f : 138.5177312231f * std::log(t - 10.0f) - 305.0447927307f;
        return Ogre::Vector3(std::clamp(red, 0.0f, 255.0f), std::clamp(green, 0.0f, 255.0f), std::clamp(blue, 0.0f, 255.0f)) / 255.0f;
    };
    static const Ogre::Vector3 screen = raw(6500.0f);
    const auto c = raw(kelvin) / screen;
    return c / std::max({c.x, c.y, c.z});
}

FixtureSignal::FixtureSignal(const FixtureProfile& profile, const Mode& mode) : mMoves(profile.moves), mFootprint(mode.footprint()), mCells(std::max(profile.cells.count(), 1)), mSuitsEye(profile.curve == "eye") {
    mGroups.resize(static_cast<std::size_t>(mCells) + 1);
    mGobos = static_cast<int>(profile.gobos.size());
    const auto places = mode.places();
    // L'ultraviolet est d'ordinaire un effet à part, laissé au repos ; seule lampe de l'appareil, c'est lui qu'on allume.
    const bool onlyUv = mode.has(Does::uv) && std::none_of(mode.channels.begin(), mode.channels.end(), [](const Channel& c) {
        return (isIntensity(c.does) && c.does != Does::dimmer && c.does != Does::uv) || c.does == Does::colorWheel || c.does == Does::cyan || c.does == Does::magenta || c.does == Does::yellow;
    });
    for (std::size_t i = 0; i < places.size(); ++i) {
        const auto& channel = mode.channels[i];
        Wire wire{channel, places[i], channel.bytes == 2 ? channel.fineAt : -1, channel.cell >= 0 && channel.cell < mCells ? channel.cell + 1 : 0};
        mHas[static_cast<std::size_t>(channel.does)] = true;
        if (onlyUv && channel.does == Does::uv) wire.channel.does = Does::white;
        // Une couleur noire n'est pas une couleur : ramenée à sa pleine force, elle passerait pour du blanc.
        if (channel.does == Does::colorWheel)
            for (auto& range : wire.channel.ranges) if (range.is == "color" && std::max({range.color.r, range.color.g, range.color.b}) < 0.004f) range.is = "closed";
        auto& group = mGroups[static_cast<std::size_t>(wire.group)];
        switch (wire.channel.does) {
            case Does::red: case Does::green: case Does::blue: group.rgb = group.lit = true; break;
            case Does::white: case Does::cell: group.white = group.lit = true; break;
            case Does::warm: group.warm = group.lit = true; break;
            case Does::amber: group.amber = group.lit = true; break;
            case Does::dimmer: group.dimmer = true; break;
            default: break;
        }
        if (wire.group > 0 && isIntensity(channel.does) && (channel.does != Does::uv || onlyUv)) mDrivesCells = true;
        mWires.push_back(std::move(wire));
    }
    for (auto& wire : mWires) {
        const bool under = mGroups[0].dimmer || mGroups[static_cast<std::size_t>(wire.group)].dimmer;
        const bool dims = wire.channel.does == Does::dimmer;
        switch (wire.channel.does) {
            case Does::pan: case Does::tilt: case Does::zoom: case Does::focus: case Does::iris: case Does::frost: case Does::cyan: case Does::magenta: case Does::yellow: case Does::temperature:
                wire.glide = true; break;
            default: wire.glide = isIntensity(wire.channel.does); break;
        }
        wire.intensity = dims ? wire.group == 0 || !mGroups[0].dimmer : isIntensity(wire.channel.does) && !under;
        findZero(wire);
    }
    // Deux obturateurs ou deux prismes : celui qui sait s'ouvrir travaille, l'autre reste au repos.
    for (const auto does : {Does::strobe, Does::prism}) {
        const auto able = [does](const Wire& w) { return w.channel.does == does && rangeFor(w.channel, "open"); };
        const auto chosen = std::find_if(mWires.begin(), mWires.end(), able);
        bool taken = false;
        for (auto at = mWires.begin(); at != mWires.end(); ++at)
            if (at->channel.does == does) { at->main = chosen == mWires.end() ? !taken : at == chosen; taken = true; }
    }
    // Ni gradateur ni couleur à doser : la lampe s'éteint par une place fermée. L'obturateur d'abord, même le second ; puis une
    // roue ; puis l'obturateur qui ne sait que clignoter ou se taire.
    if (!mDrivesCells && !mGroups[0].dimmer && !mGroups[0].lit) {
        struct Way { Does does; bool opens; };
        Wire* found = nullptr;
        for (const auto way : {Way{Does::strobe, true}, Way{Does::colorWheel, false}, Way{Does::gobo, false}, Way{Does::strobe, false}})
            for (auto& wire : mWires)
                if (!found && wire.channel.does == way.does && rangeFor(wire.channel, "closed") && (!way.opens || rangeFor(wire.channel, "open"))) found = &wire;
        if (found) {
            const auto* closed = rangeFor(found->channel, "closed");
            found->intensity = found->step = true;
            found->base = found->dark = closed->from == 0 ? 0.0f : middle(*closed);      // « Blackout -> White » : le noir est au bout
            mOnlyFlashes = found->channel.does == Does::strobe && !rangeFor(found->channel, "open");
        }
    }
    for (const auto& wire : mWires)
        if (wire.channel.does == Does::strobe && wire.main) mFlashes = wire.channel.ranges.empty() || std::any_of(wire.channel.ranges.begin(), wire.channel.ranges.end(), isFlashing);
    mLeaps = std::any_of(mWires.begin(), mWires.end(), [](const Wire& w) { return w.group == 0 && w.channel.does == Does::dimmer && w.step; });
    mDims = std::any_of(mGroups.begin(), mGroups.end(), [](const Group& g) { return g.lit || g.dimmer; });
    const auto partOf = [](Does does) -> float Parts::* {
        switch (does) {
            case Does::dimmer: return &Parts::dimmer;
            case Does::red: return &Parts::red;
            case Does::green: return &Parts::green;
            case Does::blue: return &Parts::blue;
            case Does::white: case Does::cell: return &Parts::white;
            case Does::warm: return &Parts::warm;
            case Does::amber: return &Parts::amber;
            default: return nullptr;
        }
    };
    for (std::size_t i = 0; i < mWires.size(); ++i) {
        const auto& wire = mWires[i];
        const auto part = partOf(wire.channel.does);
        if (part && wire.channel.bytes == 1 && !wire.channel.inverted && wire.channel.ranges.empty()) mPlain.push_back({wire.offset, wire.group, part, wire.intensity, wire.glide});
        else mOthers.push_back(i);
    }
    const bool rgb = std::any_of(mGroups.begin(), mGroups.end(), [](const Group& g) { return g.rgb; });
    mColors = rgb ? Colors::mixed : has(Does::cyan) || has(Does::magenta) || has(Does::yellow) ? Colors::filters
            : has(Does::colorWheel) ? Colors::wheel : Colors::white;
    for (const auto& wire : mWires)
        if (wire.channel.does == Does::prism && wire.main) {
            for (const auto* range : prismsOf(wire.channel)) mPrisms.push_back(std::clamp(static_cast<int>(std::lround(range->low)), 2, 12));
            if (mPrisms.empty()) mPrisms.push_back(profile.kind == "beam" ? 8 : 3);
        }
    if (mColors == Colors::wheel) {
        for (const auto& wire : mWires)
            if (wire.channel.does == Does::colorWheel)
                for (const auto& range : wire.channel.ranges)
                    if (range.is == "color") mWheel.emplace_back(range.color.r, range.color.g, range.color.b);
        if (mWheel.empty()) for (const auto& c : profile.wheel) mWheel.emplace_back(c.r, c.g, c.b);
        mWheel.push_back(Ogre::Vector3::UNIT_SCALE);    // la place sans filtre
    }
}

void FixtureSignal::findZero(Wire& wire) {
    const auto& channel = wire.channel;
    wire.base = wire.dark = channel.inverted ? 1.0f : 0.0f;
    if (channel.does != Does::dimmer || channel.ranges.empty()) return;
    const auto* closed = rangeFor(channel, "closed");
    float least = 0.0f;
    wire.base = 0.0f;
    if (rangeFor(channel, "value")) {
        // Nulle et pleine dans deux plages : entre les deux, ce canal fait autre chose.
        const auto rangeOf = [&](float value) { return rangeAt(channel, static_cast<int>(std::lround(value * 255.0f))); };
        wire.base = inside(channel, {"value"}, 0.0f, 0.0f);
        wire.step = rangeOf(wire.base) != rangeOf(inside(channel, {"value"}, 1.0f, 0.0f));
        if (const auto* range = rangeOf(wire.base)) least = std::min(range->low, range->high);
    } else wire.step = rangeFor(channel, "open") || std::any_of(channel.ranges.begin(), channel.ranges.end(), isFlashing);
    wire.dark = closed ? middle(*closed) : wire.base;
    // Une force qui ne descend pas jusqu'à zéro : l'octet 0 éteint, s'il ne sert à rien d'autre.
    if (const auto* zero = rangeAt(channel, 0); !closed && least > 0.005f && (!zero || zero->is == "other")) wire.dark = 0.0f;
}

float FixtureSignal::flashesFor(float wanted) const {
    if (!mFlashes) return wanted;
    for (const auto& wire : mWires)
        if (wire.channel.does == Does::strobe && wire.main) {
            const auto pulse = pulseFor(wire.channel, wanted);
            return pulse ? pulse->rate : 0.0f;
        }
    return wanted;
}

/// La plus proche d'une teinte, toutes ramenées à leur pleine force.
static std::size_t nearest(const std::vector<Ogre::Vector3>& colors, const Ogre::Vector3& hue) {
    std::size_t best = 0;
    float gap = 1e9f;
    for (std::size_t i = 0; i < colors.size(); ++i)
        if (const float far = pure(colors[i]).squaredDistance(hue); far < gap) { gap = far; best = i; }
    return best;
}

const Range* FixtureSignal::nearestColor(const Channel& channel, const Ogre::Vector3& hue, float& gap) const {
    const Range* best = nullptr;
    gap = pure(hue).squaredDistance(Ogre::Vector3::UNIT_SCALE);      // la place sans filtre
    if (rangeFor(channel, "open") == nullptr) gap = 1e9f;
    for (const auto& range : channel.ranges)
        if (range.is == "color")
            if (const float far = pure({range.color.r, range.color.g, range.color.b}).squaredDistance(pure(hue)); far < gap) { gap = far; best = &range; }
    return best ? best : rangeFor(channel, "open");
}

void FixtureSignal::fit(Ogre::Vector3* cells) const {
    if (!mDrivesCells && mCells > 1) {
        Ogre::Vector3 sum = Ogre::Vector3::ZERO;
        for (int i = 0; i < mCells; ++i) sum += cells[i];
        std::fill(cells, cells + mCells, sum / static_cast<float>(mCells));
    }
    if (mColors == Colors::white) for (int i = 0; i < mCells; ++i) cells[i] = Ogre::Vector3(most(cells[i]));
    else if (mColors == Colors::wheel)
        for (int i = 0; i < mCells; ++i)
            if (const float m = most(cells[i]); m > 1e-5f) cells[i] = pure(mWheel[nearest(mWheel, cells[i] / m)]) * m;
}

float FixtureSignal::command(float shown) const { return mSuitsEye ? shown : lightFor(shown); }
float FixtureSignal::order(float light) const { return mSuitsEye ? shownFor(light) : light; }
float FixtureSignal::lightOf(float order) const { return mSuitsEye ? lightFor(order) : order; }

FixtureSignal::Parts FixtureSignal::split(const Group& group, const Ogre::Vector3& color) const {
    Parts out;
    if (!group.rgb) {               // un seul blanc, ou deux qui font la même chose
        out.white = out.warm = out.amber = command(most(color));
        return out;
    }
    if (!group.white && !group.warm && !group.amber) {
        out.red = command(color.x);
        out.green = command(color.y);
        out.blue = command(color.z);
        return out;
    }
    // La part commune passe aux lampes blanches, retirée des trois couleurs : la teinte ne pâlit pas. Compté en lumière,
    // puisque c'est elle qui s'ajoute.
    Ogre::Vector3 left(lightFor(color.x), lightFor(color.y), lightFor(color.z));
    const auto take = [&](const Ogre::Vector3& lamp) {
        float part = 1e9f;
        for (int i = 0; i < 3; ++i) if (lamp[i] > 0.0f) part = std::min(part, left[i] / lamp[i]);
        part = std::max(part, 0.0f);
        for (int i = 0; i < 3; ++i) left[i] = std::max(left[i] - lamp[i] * part, 0.0f);
        return order(part);
    };
    if (group.white) out.white = take(Ogre::Vector3::UNIT_SCALE);
    if (group.warm) out.warm = take(kWarm);
    if (group.amber) out.amber = take(kAmber);
    out.red = order(left.x);
    out.green = order(left.y);
    out.blue = order(left.z);
    return out;
}

float FixtureSignal::encode(const LampState& state, const Ogre::Vector3* cells, std::vector<Value>& out) const {
    out.clear();
    static thread_local std::vector<Parts> parts;
    parts.assign(mGroups.size(), {});
    const bool general = mGroups[0].dimmer;
    Ogre::Vector3 whole = Ogre::Vector3::ZERO;
    for (int i = 0; i < mCells; ++i) whole += cells[i];
    whole /= static_cast<float>(mCells);
    const float strongest = std::min(most(whole), 1.0f);
    const auto hue = strongest > 1e-5f ? whole / strongest : pure(state.hue);
    // Tout l'appareil : le gradateur prend le niveau, les couleurs restent à leur pleine force.
    parts[0] = split(mGroups[0], general ? hue : whole * state.level);
    parts[0].dimmer = command(mDrivesCells ? state.level : state.level * strongest);
    const auto given = [&](float order, bool leaps) { return leaps ? (order >= kLeastLit ? 1.0f : 0.0f) : unit(order); };
    float light = given(!mDims ? state.level * strongest : parts[0].dimmer, !mDims || mLeaps);
    if (mOnlyFlashes && flashesFor(state.strobe) <= 0.0f) light = 0.0f;
    if (mDrivesCells) {
        float sum = 0.0f;
        int driven = 0;
        for (int i = 0; i < mCells; ++i) {
            const auto& group = mGroups[static_cast<std::size_t>(i) + 1];
            if (!group.lit && !group.dimmer) continue;
            const float own = general ? 1.0f : state.level, m = most(cells[i]);
            auto& cell = parts[static_cast<std::size_t>(i) + 1];
            cell = split(group, group.dimmer ? (m > 1e-5f ? cells[i] / m : hue) : cells[i] * own);
            cell.dimmer = command(m * own);
            sum += unit(cell.dimmer);
            ++driven;
        }
        const float mean = sum / static_cast<float>(std::max(driven, 1));
        light = general ? light * mean : mGroups[0].lit ? std::max(unit(command(state.level * strongest)), mean) : mean;
    }

    for (const auto& plain : mPlain) out.push_back({plain.offset, -1, unit(parts[static_cast<std::size_t>(plain.group)].*plain.part), 1, plain.intensity, plain.glide});
    // Plusieurs roues : une seule colore, celle qui s'en approche le plus ; les autres restent ouvertes.
    const Wire* coloring = nullptr;
    if (mColors == Colors::wheel) {
        float least = 1e9f, gap = 0.0f;
        for (const auto rank : mOthers)
            if (const auto& wire = mWires[rank]; wire.channel.does == Does::colorWheel && nearestColor(wire.channel, hue, gap) && gap < least - 1e-5f) { least = gap; coloring = &wire; }
    }
    for (const auto rank : mOthers) {
        const auto& wire = mWires[rank];
        const auto& channel = wire.channel;
        if (!wire.main) {                               // l'autre obturateur, l'autre prisme : au repos, sauf si c'est lui qui éteint
            const float still = !wire.step ? channel.rest : light <= 0.0f ? wire.dark : middle(*rangeFor(channel, "open"));
            out.push_back({wire.offset, wire.fine, unit(still), channel.bytes, wire.intensity, wire.glide, wire.base, wire.dark, wire.step});
            continue;
        }
        const auto& part = parts[static_cast<std::size_t>(wire.group)];
        float v = channel.rest;
        bool ranged = false;                            // une plage donne un octet exact, jamais retourné
        if (wire.step && channel.does != Does::dimmer && light <= 0.0f) {
            out.push_back({wire.offset, wire.fine, wire.dark, channel.bytes, true, wire.glide, wire.base, wire.dark, true});
            continue;
        }
        switch (channel.does) {
            case Does::dimmer:
                v = part.dimmer;
                if (channel.ranges.empty()) break;
                // Un canal partagé avec des éclats : la force n'en occupe qu'une partie.
                ranged = true;
                if (v < (wire.step ? kLeastLit : 0.002f)) v = wire.dark;
                else if (rangeFor(channel, "value")) {
                    v = inside(channel, {"value"}, v, channel.rest);
                    if (wire.step && v == wire.base) v = wire.dark;
                } else if (const auto* open = rangeFor(channel, "open")) v = middle(*open);
                else if (const auto* range = rangeAt(channel, static_cast<int>(v * 255.0f + 0.5f)); range && isFlashing(*range)) v = wire.dark;    // rien n'y brille sans clignoter
                break;
            case Does::red: v = part.red; break;
            case Does::green: v = part.green; break;
            case Does::blue: v = part.blue; break;
            case Does::white: case Does::cell: v = part.white; break;
            case Does::warm: v = part.warm; break;
            case Does::amber: v = part.amber; break;
            case Does::cyan: v = 1.0f - command(hue.x); break;
            case Does::magenta: v = 1.0f - command(hue.y); break;
            case Does::yellow: v = 1.0f - command(hue.z); break;
            case Does::colorWheel:
                // Un appareil qui mélange ses couleurs laisse sa roue ouverte. Si rien ne dit où elle l'est, elle ne bouge pas.
                if (&wire != coloring && !channel.ranges.empty() && !rangeFor(channel, "open")) ranged = true;
                else if (float gap = 0.0f; const auto* range = nearestColor(channel, &wire == coloring ? hue : Ogre::Vector3::UNIT_SCALE, gap)) v = middle(*range), ranged = true;
                else if (mColors == Colors::wheel && mWheel.size() > 1)
                    v = static_cast<float>(nearest(mWheel, hue)) / static_cast<float>(mWheel.size() - 1);
                // Aucune teinte dite, et le repos est le noir : la première place allumée, quelle qu'elle soit.
                if (const auto* held = rangeAt(channel, static_cast<int>(v * 255.0f + 0.5f)); wire.step && held && held->is == "closed")
                    for (const auto& range : channel.ranges) if (range.is != "closed") { v = middle(range); ranged = true; break; }
                break;
            case Does::strobe:
                ranged = true;                          // le repos est un octet exact, même sur un canal retourné
                if (const auto pulse = pulseFor(channel, state.strobe)) {
                    ranged = !channel.ranges.empty();
                    v = pulse->value;
                } else if (const auto* open = rangeFor(channel, "open")) v = middle(*open);
                break;
            case Does::gobo:
                ranged = !channel.ranges.empty();
                if (!ranged) { if (mGobos > 0) v = static_cast<float>(state.gobo) / static_cast<float>(mGobos); break; }
                if (const auto* open = rangeFor(channel, "open")) v = middle(*open);       // le motif peut être sur l'autre roue
                if (state.gobo > 0)
                    for (const auto& range : channel.ranges)
                        if (range.is == "gobo" && static_cast<int>(std::lround(range.low)) == state.gobo) { v = middle(range); break; }
                break;
            case Does::goboTurn: v = turnValue(channel, state.goboTurn, state.goboAngle); ranged = true; break;
            case Does::prismTurn: v = turnValue(channel, state.prismTurn, state.prismAngle); ranged = true; break;
            case Does::prism:
                if (channel.ranges.empty()) v = state.prism ? 1.0f : 0.0f;
                else {
                    const auto all = state.prism > 0 ? prismsOf(channel) : std::vector<const Range*>{};
                    const auto* range = state.prism > 0 && static_cast<std::size_t>(state.prism) <= all.size() ? all[static_cast<std::size_t>(state.prism) - 1] : rangeFor(channel, "open");
                    if (range) v = middle(*range);
                    ranged = true;
                }
                break;
            case Does::pan: if (mMoves.pan > 0.0f) v = unit(0.5f + state.pan / mMoves.pan); else ranged = true; break;
            case Does::tilt: if (mMoves.tilt > 0.0f) v = unit(0.5f + state.tilt / mMoves.tilt); else ranged = true; break;
            case Does::iris: ranged = true; if (rangeFor(channel, "value")) v = inside(channel, {"value"}, 1.0f, v); break;        // grand ouvert, sinon au repos
            case Does::zoom: v = state.zoom; break;
            case Does::focus: v = state.focus; break;
            case Does::frost: v = state.frost; break;
            default: ranged = true; break;              // valeur de repos, telle qu'elle est écrite dans la fiche
        }
        v = unit(v);
        out.push_back({wire.offset, wire.fine, channel.inverted && !ranged ? 1.0f - v : v, channel.bytes, wire.intensity, wire.glide, wire.base, wire.dark, wire.step});
    }
    return light;
}

void FixtureSignal::decode(const std::uint8_t* bytes, LampState& state, Ogre::Vector3* cells) const {
    state = {};
    static thread_local std::vector<Parts> parts;
    parts.assign(mGroups.size(), {});
    for (std::size_t i = 0; i < parts.size(); ++i) parts[i].dimmer = mGroups[i].dimmer ? 0.0f : 1.0f;
    Ogre::Vector3 filter = Ogre::Vector3::UNIT_SCALE, wheel = Ogre::Vector3::UNIT_SCALE;
    bool shut = false;
    for (const auto& wire : mWires) {
        const auto& channel = wire.channel;
        auto& part = parts[static_cast<std::size_t>(wire.group)];
        const int byte = bytes[wire.offset];
        if (wire.step && channel.does != Does::dimmer)
            if (const auto* range = rangeAt(channel, byte); range && range->is == "closed") shut = true;
        if (!wire.main) continue;
        float v = channel.bytes == 2 ? static_cast<float>(byte * 256 + bytes[wire.fine >= 0 ? wire.fine : wire.offset + 1]) / 65535.0f : static_cast<float>(byte) / 255.0f;
        if (channel.inverted) v = 1.0f - v;
        switch (channel.does) {
            case Does::dimmer:
                if (const auto* range = rangeAt(channel, byte)) {
                    v = range->is == "value" ? unit(read(*range, byte)) : range->is == "closed" ? 0.0f : 1.0f;
                    if (isFlashing(*range)) state.strobe = std::max(read(*range, byte), 0.0f);
                }
                part.dimmer = std::max(part.dimmer, mSuitsEye ? v : shownFor(v));
                break;
            case Does::red: part.red = lightOf(v); break;
            case Does::green: part.green = lightOf(v); break;
            case Does::blue: part.blue = lightOf(v); break;
            case Does::white: case Does::cell: part.white = lightOf(v); break;
            case Does::warm: part.warm = lightOf(v); break;
            case Does::amber: part.amber = lightOf(v); break;
            case Does::cyan: filter.x = mSuitsEye ? 1.0f - v : shownFor(1.0f - v); break;
            case Does::magenta: filter.y = mSuitsEye ? 1.0f - v : shownFor(1.0f - v); break;
            case Does::yellow: filter.z = mSuitsEye ? 1.0f - v : shownFor(1.0f - v); break;
            case Does::colorWheel:
                if (channel.ranges.empty()) { if (mWheel.size() > 1) wheel = pure(mWheel[static_cast<std::size_t>(std::lround(v * static_cast<float>(mWheel.size() - 1)))]); }
                else if (const auto* range = rangeAt(channel, byte); range && range->is == "color") wheel = pure({range->color.r, range->color.g, range->color.b});
                break;
            case Does::strobe:
                if (channel.ranges.empty()) state.strobe = v > 0.01f ? v * kPlainStrobe : 0.0f;
                else if (const auto* range = rangeAt(channel, byte)) {
                    if (range->is == "closed") shut = shut || shutOf(channel);
                    else if (isFlashing(*range) && (byte != restOf(channel) || rangeFor(channel, "open"))) state.strobe = std::max(read(*range, byte), 0.0f);
                }
                break;
            case Does::gobo:
                if (channel.ranges.empty()) state.gobo = static_cast<int>(std::lround(v * static_cast<float>(mGobos)));
                else if (const auto* range = rangeAt(channel, byte); range && range->is == "gobo" && byte != restOf(channel)) state.gobo = static_cast<int>(std::lround(range->low));
                break;
            case Does::goboTurn: turnRead(channel, v, byte, state.goboTurn, state.goboAngle); break;
            case Does::prismTurn: turnRead(channel, v, byte, state.prismTurn, state.prismAngle); break;
            case Does::prism:
                if (channel.ranges.empty()) state.prism = v > 0.5f ? 1 : 0;
                else if (const auto* range = rangeAt(channel, byte); range && range->is == "value") {
                    const auto all = prismsOf(channel);
                    const auto at = std::find(all.begin(), all.end(), range);
                    state.prism = at == all.end() ? 0 : static_cast<int>(at - all.begin()) + 1;
                }
                break;
            case Does::pan: state.pan = (v - 0.5f) * mMoves.pan; break;
            case Does::tilt: state.tilt = (v - 0.5f) * mMoves.tilt; break;
            case Does::zoom: state.zoom = v; break;
            case Does::focus: state.focus = v; break;
            case Does::frost: state.frost = v; break;
            default: break;
        }
    }
    const auto sum = [](const Group& group, const Parts& part) {
        Ogre::Vector3 color;
        if (group.rgb) color = Ogre::Vector3(part.red, part.green, part.blue) + Ogre::Vector3(part.white) + kWarm * part.warm + kAmber * part.amber;
        else color = Ogre::Vector3(std::max({part.white, part.warm, part.amber}));
        const float m = std::max(most(color), 1.0f);
        return Ogre::Vector3(shownFor(color.x / m), shownFor(color.y / m), shownFor(color.z / m));
    };
    state.level = shut ? 0.0f : parts[0].dimmer;
    const auto whole = mGroups[0].lit ? sum(mGroups[0], parts[0]) : filter * wheel;
    state.hue = pure(whole);
    for (int i = 0; i < mCells; ++i) {
        const auto& group = mGroups[static_cast<std::size_t>(i) + 1];
        const auto& part = parts[static_cast<std::size_t>(i) + 1];
        cells[i] = group.lit ? sum(group, part) * part.dimmer : whole * part.dimmer;
    }
}

} // namespace bbfx::light
