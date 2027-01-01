#include "LightPatternNode.h"
#include "Placed.h"
#include "../../audio/Music.h"
#include "../../audio/Sound.h"
#include "../../core/Animator.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Score.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <utility>

namespace bbfx {

using namespace pattern;

LightPatternNode::LightPatternNode(const std::string& name) : AnimationNode(name) {
    NodeSettings(*this, mSpec)
        .choice("pattern", "Pattern", "run", kinds(), "What the light draws on the fixtures linked to this node")
        .choice("drive", "Driven by", "time", drives(),
                "Time: the beat. Sound: the level of the music. Hit: every drum hit, or a rise of the Hit input. Notes: a MIDI keyboard, low notes on one side, high notes on the other. Section: goes through once in every section of the score")
        .number("level", "Level", 1.0f, 0.0f, 2.0f, "Weight of this layer; above 1, its light grows")
        .choice("blend", "Blend", "multiply", light::blendNames(), "How this layer covers what is already on the fixtures")
        .choice("grain", "Grain", "cell", grains(), "The smallest thing that lights up: a cell, a whole fixture, a row or a column of a panel")
        .choice("direction", "Direction", "natural", directions(), "Which way the pattern goes in the scene. Natural: drops fall, flames rise, waves leave from the middle. From a point: a sphere. From an axis: a cylinder")
        .choice("plane", "Seen from", "front", planes(), "The plane of the flat patterns, and the axis of the round ones. Each: every fixture has its own whole pattern")
        .number("size", "Size", 0.3f, 0.0f, 2.0f, "Length of the head, width of the wave, size of the discs, of the clouds or of the flames")
        .number("tail", "Tail", 0.3f, 0.0f, 2.0f, "What the light leaves behind it, or how soft its edge is")
        .number("number", "Number", 1.0f, 1.0f, 64.0f, "How many at once: heads, waves, branches, bars, discs, squares; first digit of the countdown")
        .number("speed", "Speed", 0.25f, -8.0f, 8.0f, "Turns per beat; driven by a section, turns in the whole section, one at least. Under 0, the other way. Sparkles and squares change four times in a turn")
        .number("phase", "Phase", 0.0f, 0.0f, 1.0f, "Moves it ahead by this share of a turn: link an LFO or a sequencer")
        .number("spread", "Offset per fixture", 0.0f, -1.0f, 1.0f, "0: every fixture together. Otherwise, each one starts this many turns after the one before")
        .choice("order", "Order of the fixtures", "forward", orders(), "Who starts first, with an offset per fixture or from one fixture to the next. Outward: from the middle of the row")
        .number("amount", "Amount", 1.0f, 0.0f, 1.0f, "How many cells sparkle, how many drops fall, how full the filling is, how open the clouds are")
        .number("variety", "Variety", 0.0f, 0.0f, 1.0f, "Every line has its own speed and its own moment")
        .number("fall", "Fall", 0.5f, 0.0f, 8.0f, "Beats a hit, a note, a sparkle or the peak of a meter takes to go out")
        .choice("band", "Listens to", "all", {"low", "mid", "high", "all", "each"}, "Each: the first fixture hears the lows, the last one the highs")
        .choice("hit_by", "Hit by", "kick", {"kick", "snare", "hat", "any", "input"}, "Input: only the Hit input")
        .count("low_note", "Lowest note", 48, 0, 127, "MIDI number of the note at one end")
        .count("high_note", "Highest note", 72, 0, 127, "MIDI number of the note at the other end")
        .choice("fill_by", "Fills by", "shutter", fills())
        .choice("matter", "Matter", "soft", matters(), "Soft clouds, thin veins, living cells or sliding sheets")
        .choice("drawing", "Drawing", "eye", LightDrawing::names(), "A small animated drawing, for panels")
        .text("words", "Words", "EREIMUL", "Blinked in Morse code; one turn is eight dots")
        .toggle("ring", "Ring", false, "Rings instead of full discs")
        .number("orbit", "Orbit", 0.0f, 0.0f, 2.0f, "Distance of the discs from the middle; they turn around it")
        .number("twist", "Twist", 0.0f, -4.0f, 4.0f, "Turns the light into a helix along its axis")
        .number("turn", "Turn", 0.0f, -360.0f, 360.0f, "Turns the drawing, in degrees")
        .number("spin", "Spin", 0.0f, -2.0f, 2.0f, "Turns of the drawing per beat")
        .count("starts", "Starting points", 1, 1, 8, "Waves that start from several places and cross")
        .toggle("upright", "Rising bars", false, "The notes of the spectrum rise instead of shining")
        .toggle("rebound", "Rebound", false, "Waves come back from the edges, drops splash, bars fall back like a ball")
        .toggle("cross", "Crossed", false, "Every other fixture goes the other way")
        .choice("mirror", "Symmetry", "none", {"none", "halves", "quarters"}, "Around the middle")
        .toggle("invert", "Inverted", false, "Light and dark change places")
        .number("iris", "Iris", 1.0f, 0.0f, 1.0f, "Closes the light around the middle")
        .choice("colors", "Colors", "first", colorings(), "First: only the first color. Place, level: from one color to the other. Pass: they take turns. Note: from the low notes to the high ones")
        .color("color", "Color", Ogre::ColourValue::White)
        .color("second", "Second color", Ogre::ColourValue::White)
        .place("center", Ogre::Vector3::ZERO, "Moves the middle of the pattern, from the middle of the fixtures or from the linked object")
        .link("from", "Link an object here: the light starts from it")
        .input("hit", 0.0f, "Every rise above 0.5 launches the light, when it is driven by hits")
        .input("note", 60.0f, "MIDI number of a note given by a link; Gate says when it sounds")
        .input("gate", 0.0f, "Above 0, the linked note is held, with this force");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("light"));
    setPortTooltip("light", "Link it to the Light input of the fixtures.");
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    showUseful();
}

float LightPatternNode::in(const char* name) const {
    const float value = valueOf(*this, name);
    return std::isfinite(value) ? value : 0.0f;
}

int LightPatternNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    return static_cast<int>(std::max<std::ptrdiff_t>(std::ranges::find(param->choices, param->stringVal) - param->choices.begin(), 0));
}

void LightPatternNode::restartAt(double) {
    for (auto* pace : {&mPace, &mSpin, &mApart, &mDrift}) pace->restart();
    mEar.restart();
}

void LightPatternNode::showUseful() {
    const int kind = pick("pattern"), drive = pick("drive"), direction = kind == Lighthouse ? static_cast<int>(Around) : pick("direction") - 1, plane = pick("plane");
    const int band = pick("band"), colors = pick("colors"), fillBy = pick("fill_by"), drawing = pick("drawing");
    const bool ringed = isOn("ring"), orbits = in("orbit") > 0.0f, several = mSpec.getParam("starts")->intVal > 1, closing = in("iris") < 1.0f, folded = pick("mirror") > 0;
    // Plus un : jamais égal à l'état de départ, tout à zéro.
    const std::array<int, 13> now = {kind + 1, drive, direction, plane, band, colors, fillBy, drawing, ringed, orbits, several, closing, folded};
    if (std::exchange(mShownFor, now) == now) return;
    const auto show = [&](const char* name, bool useful) { mSpec.getParam(name)->hidden = !useful; };
    const auto is = [kind](std::initializer_list<int> all) { return std::find(all.begin(), all.end(), kind) != all.end(); };
    const bool hit = drive == Hit, notes = drive == Notes, cued = hit || notes, flat = is({Checks, Discs, Bars, Drawing}), each = plane == Each, oneByOne = direction == Fixtures;
    const bool rings = kind == Discs && ringed && hit, twinkles = kind == Sparkle && !notes;       // un anneau par coup ; des points sans place
    const bool waits = !is({Spectrum, Meter, Clouds}) && !(is({Sparkle, Bounce, Checks}) && cued) && !(kind == Discs && notes);     // un appareil peut partir après l'autre
    show("direction", !is({Lighthouse, Discs, Bars, Drawing}) && !(twinkles && colors != Place));
    show("plane", !twinkles || colors == Place || closing || folded);
    show("size", !is({Checks, Morse, River, Fill}) && !(kind == Spectrum && !notes) && !(kind == Sparkle && hit) && !rings);
    show("tail", is({Run, Wave, Drops, Lighthouse, Bounce, Fill, Checks, Discs, Bars}) && !(kind == Bounce && notes) && !(kind == Fill && fillBy == Stacked));
    show("number", is({Run, Wave, Spectrum, Meter, Lighthouse, Bars, Morse}) || (kind == Checks && !oneByOne) || (is({Drops, Bounce}) && !cued) || (kind == Discs && !notes && !rings)
                       || (kind == Fill && fillBy == Stacked) || (kind == Drawing && drawing == 6));
    show("speed", !(kind == Sparkle && hit));
    show("phase", !is({Spectrum, Meter, River}) && !(is({Run, Wave, Sparkle, Drops, Bounce, Checks}) && cued) && !(kind == Fill && (hit || drive == Section)) && !(kind == Discs && notes) && !rings);
    show("spread", waits);
    show("order", waits || oneByOne || (kind == Meter && band == 4));
    show("amount", is({Sparkle, Fill, Clouds, Fire, Checks}) || (kind == River && !cued) || (is({Spectrum, Drops}) && !notes) || (kind == Discs && !notes && !rings && !(orbits && (drive == Time || drive == Section))));
    show("variety", !is({Spectrum, Meter, River, Checks, Drawing, Morse}) && !(kind == Clouds && !each) && !(kind == Bars && colors != Pass));
    show("fall", (cued && !(is({Run, Drops}) || (is({Checks, Fill}) && hit))) || is({Sparkle, Meter}));
    show("band", kind != Spectrum && (drive == Heard || (is({Meter, River}) && !cued)));
    show("hit_by", hit);
    show("low_note", notes);
    show("high_note", notes);
    show("fill_by", kind == Fill);
    show("matter", kind == Clouds);
    show("drawing", kind == Drawing);
    show("words", kind == Morse);
    show("ring", kind == Discs);
    show("orbit", kind == Discs && !notes && !rings);
    show("twist", is({Run, Wave, Lighthouse}) && direction == Around && !each);
    show("turn", flat);
    show("spin", flat);
    show("starts", kind == Wave);
    show("upright", kind == Spectrum);
    show("rebound", is({Wave, Drops}) || (kind == Bounce && !cued));
    show("cross", !twinkles && !oneByOne && !(kind == Wave && several && (direction == Point || direction == Axis || direction < 0)));
}

std::vector<bool> LightPatternNode::morse(const std::string& words) {
    static const std::map<char, const char*> kCode = {
        {'A', ".-"}, {'B', "-..."}, {'C', "-.-."}, {'D', "-.."}, {'E', "."}, {'F', "..-."}, {'G', "--."}, {'H', "...."}, {'I', ".."}, {'J', ".---"}, {'K', "-.-"}, {'L', ".-.."},
        {'M', "--"}, {'N', "-."}, {'O', "---"}, {'P', ".--."}, {'Q', "--.-"}, {'R', ".-."}, {'S', "..."}, {'T', "-"}, {'U', "..-"}, {'V', "...-"}, {'W', ".--"}, {'X', "-..-"},
        {'Y', "-.--"}, {'Z', "--.."}, {'0', "-----"}, {'1', ".----"}, {'2', "..---"}, {'3', "...--"}, {'4', "....-"}, {'5', "....."}, {'6', "-...."}, {'7', "--..."}, {'8', "---.."}, {'9', "----."}};
    std::vector<bool> code;
    const auto rest = [&](std::size_t dots) {       // un silence d'au moins cette longueur, jamais au début
        std::size_t dark = 0;
        while (dark < code.size() && !code[code.size() - 1 - dark]) ++dark;
        if (!code.empty()) for (; dark < dots; ++dark) code.push_back(false);
    };
    for (const unsigned char letter : words) {
        const auto found = kCode.find(static_cast<char>(std::toupper(letter)));
        if (found == kCode.end()) { rest(7); continue; }
        for (const char* sign = found->second; *sign; ++sign) {
            code.insert(code.end(), *sign == '-' ? 3u : 1u, true);
            code.push_back(false);
        }
        rest(3);
    }
    rest(7);
    return code;
}

void LightPatternNode::advance(double beat) {
    const float speed = std::clamp(in("speed"), -64.0f, 64.0f);
    mNow.backwards = speed < 0.0f;
    mNow.pace = std::abs(speed);
    // Ce qui se répète à chaque tour rejoint le battement après un changement d'allure ; deux tours, car une couleur sur deux revient.
    // Un mot, un décompte ou un tirage ne se répète pas : il le rejoint sans perdre le compte de ses tours.
    const bool countdown = mNow.kind == Drawing && mNow.drawing.kind == 6, repeats = mNow.kind != Clouds && mNow.kind != Fire && mNow.kind != Drops && mNow.variety == 0.0f;
    const bool counts = countdown || mNow.kind == Sparkle || mNow.kind == Morse || (mNow.kind == Fill && mNow.fillBy == Random);
    // À l'envers, le motif se regarde dans un miroir : son moment change de signe, phase comprise, et sa place ne saute pas.
    const float phase = in("phase"), way = mNow.backwards && !countdown ? -1.0f : 1.0f;
    double moment = mPace.at(beat, speed * 0.5, repeats, !counts) * 2.0 * way + phase * way;
    // Les files s'écartent, et le courant avance, du chemin fait : tourner « Variété » ou « Taille » ne refait pas celui d'avant.
    const double apart = mApart.at(beat, static_cast<double>(speed) * mNow.variety) * way, carry = 1.0 / std::max(mNow.size, 0.02f) / 0.6;
    mNow.apart = mNow.variety > 0.0f ? apart : 0.0;
    mNow.flow = mDrift.at(beat, speed * carry) + phase * carry;

    // La partition, sinon les parties trouvées dans le morceau, sinon seize battements.
    double start = std::floor(beat / 16.0) * 16.0, length = 16.0;
    long long section = static_cast<long long>(std::floor(beat / 16.0));
    const auto& score = Score::instance();
    if (const int at = score.sectionAt(beat); at >= 0) {
        start = score.sections[static_cast<std::size_t>(at)].start();
        length = score.sections[static_cast<std::size_t>(at)].length();
        section = at;
    } else if (const auto& parts = Music::instance().getMap().sections; score.sections.empty() && Music::instance().isAnalyzed())
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (beat >= parts[i].bar * 4.0 && beat < (parts[i].bar + parts[i].bars) * 4.0) { start = parts[i].bar * 4.0; length = parts[i].bars * 4.0; section = static_cast<long long>(i); }
    if (mNow.drive == Section) {
        const double through = std::clamp((beat - start) / std::max(length, 1e-6), 0.0, 1.0);
        const double done = through * std::max(1.0, std::round(static_cast<double>(mNow.pace)));
        moment = static_cast<double>(section) * 64.0 + done + phase * way;
        if (mNow.kind == Morse) moment = done * static_cast<double>(mNow.code.size()) / 8.0 + phase * way;      // le mot entier, du début
        mNow.apart = done * mNow.variety;
        mNow.flow = (done * way + phase) * carry;
        if (countdown) {       // le décompte tombe juste au changement
            const double left = start + length - beat;
            const int from = std::max(static_cast<int>(mNow.number), 1);
            moment = left > from ? 0.0 : from - left;
            mNow.strength = left > from ? 0.0f : mNow.strength;
        }
    }
    // Ce qui change par à-coups change plusieurs fois par tour : d'office, à chaque battement.
    const float steps = mNow.kind == Morse ? 8.0f : mNow.kind == Sparkle || mNow.kind == Checks ? 4.0f : 1.0f;
    mNow.pace *= steps;
    mNow.moment = moment = moment * steps;

    if (mNow.kind != Fill) return;
    mNow.passage = static_cast<long long>(std::floor(moment));
    float full = static_cast<float>(moment - std::floor(moment));
    if (mNow.drive == Section) full = static_cast<float>(std::clamp((beat - start) / std::max(length, 1e-6), 0.0, 1.0)), mNow.passage = section;
    else if (mNow.drive == Heard) full = mNow.heard;
    else if (mNow.drive == Hit) {
        full = mNow.cues.empty() ? 0.0f : std::min(1.0f, mNow.cues.front().age * std::max(mNow.pace, 0.01f));
        mNow.passage = mNow.cues.empty() ? 0 : mNow.cues.front().number / 4u;
    } else if (mNow.drive == Notes) {
        full = 0.0f;
        for (const auto& cue : mNow.cues) full = std::max(full, cue.place * (cue.since <= 0.0f ? 1.0f : std::max(0.0f, 1.0f - cue.since / std::max(mNow.fall, 1e-3f))));
    } else if (mNow.pace == 0.0f) full = 1.0f;                      // à vitesse nulle, l'entrée « Amount » remplit seule
    mNow.progress = full * mNow.amount;
}

void LightPatternNode::hear(double beat) {
    mBand = pick("band");
    mNow.eachBand = mBand == 4 && mNow.kind == Meter;
    mNow.heard = levelAt(0.0);
    if (mNow.kind == Spectrum) mNow.bands = Sound::instance().getBands();
    if (mNow.kind != Meter) return;
    const int count = mNow.eachBand ? Now::kPeaks : 0;
    const float pace = std::max(mNow.fall, 0.05f);
    const bool cued = mNow.drive == Hit || mNow.drive == Notes;
    // Le passé se relève aux seizièmes de battement : d'une image à l'autre les mêmes instants sont relus, et la pointe ne tremble pas.
    constexpr double kFine = 16.0;
    const double grid = mEar.getBeat(beat) * kFine, since = grid - std::floor(grid);
    const auto agoOf = [&](std::size_t back) { return (since + static_cast<double>(back)) / kFine; };
    mPast.resize(cued ? 0u : static_cast<std::size_t>(std::min(std::ceil(pace * 2.0f * static_cast<float>(kFine)), 256.0f)));
    for (std::size_t back = 0; back < mPast.size(); ++back)
        mPast[back] = mNow.eachBand ? std::array<float, 3>{mEar.levelAt(0.0f, agoOf(back)), mEar.levelAt(1.0f, agoOf(back)), mEar.levelAt(2.0f, agoOf(back))} : std::array<float, 3>{levelAt(agoOf(back)), 0.0f, 0.0f};
    for (int i = 0; i <= count; ++i) {
        const float at = 2.0f * static_cast<float>(i) / Now::kPeaks;        // du grave à l'aigu
        const auto below = static_cast<std::size_t>(std::min(static_cast<int>(at), 1));
        const auto of = [&](const std::array<float, 3>& levels) { return mNow.eachBand ? levels[below] + (levels[below + 1] - levels[below]) * (at - static_cast<float>(below)) : levels[0]; };
        float now = mNow.eachBand ? mEar.levelAt(at, 0.0) : mNow.heard;
        if (cued) {
            now = 0.0f;
            for (const auto& cue : mNow.cues) now = std::max(now, cue.strength * std::max(0.0f, 1.0f - cue.since / pace));
        }
        // Le point : le plus haut niveau récent, moins ce dont il est tombé depuis, de plus en plus vite.
        float peak = now;
        for (std::size_t back = 0; back < mPast.size(); ++back) {
            const float fallen = static_cast<float>(agoOf(back)) / pace;
            peak = std::max(peak, of(mPast[back]) - fallen * fallen * 0.5f);
        }
        mNow.level[static_cast<std::size_t>(i)] = now;
        mNow.peak[static_cast<std::size_t>(i)] = peak;
    }
}

void LightPatternNode::trace() {
    const bool heard = mNow.drive == Heard, starts = heard && (mNow.kind == Drops || mNow.kind == Sparkle);
    if (!starts && mNow.kind != River && !(heard && (mNow.kind == Run || mNow.kind == Wave))) return;
    const float pace = std::max(mNow.pace, 1e-3f);
    mNow.lag = 0.0f;
    if (!starts) mNow.traced = 1.0f + (mNow.kind == River ? std::abs(mNow.spread) * static_cast<float>(std::max(mGroup.lamps() - 1, 0)) : 0.0f);
    else {
        // Ce qui est parti garde le son de son départ : les relevés tombent toujours aux mêmes moments, jusqu'au plus vieux qu'on voie encore.
        mNow.traced = mNow.kind == Sparkle ? 13.0f : (mNow.number + mNow.size + mNow.tail + 0.5f) / (1.0f - 0.7f * mNow.variety);
        const double grid = mNow.moment / mNow.traced * Now::kTrace;
        mNow.lag = static_cast<float>(grid - std::floor(grid));
    }
    for (int i = 0; i <= Now::kTrace; ++i) mNow.trace[static_cast<std::size_t>(i)] = levelAt(static_cast<double>(mNow.traced) * (static_cast<double>(i) + mNow.lag) / Now::kTrace / pace);
}

void LightPatternNode::update() {
    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    const auto* animator = Animator::instance();
    const bool linked = animator && !animator->getSourcePorts(mInputs.at("gate")).empty();
    mEar.listen(beat, in("hit"), in("note"), in("gate"), linked);
    mGroup.gather(*this);
    showUseful();

    auto& now = mNow;
    now.kind = pick("pattern");
    now.drive = pick("drive");
    now.grain = pick("grain");
    now.direction = now.kind == Lighthouse ? static_cast<int>(Around) : pick("direction") - 1;
    mNatural = now.direction < 0;
    if (mNatural) now.direction = naturalOf(now.kind);
    now.plane = pick("plane");
    now.colors = pick("colors");
    now.fillBy = pick("fill_by");
    now.matter = pick("matter");
    now.order = pick("order");
    now.blend = pick("blend");
    now.mirror = pick("mirror");
    now.cross = isOn("cross");
    now.invert = isOn("invert");
    now.rebound = isOn("rebound");
    now.ring = isOn("ring");
    now.upright = isOn("upright");
    const float level = std::max(in("level"), 0.0f);
    now.strength = std::min(level, 1.0f);
    now.light = std::max(level, 1.0f);
    now.size = std::clamp(in("size"), 0.0f, 16.0f);
    now.tail = std::clamp(in("tail"), 0.0f, 16.0f);
    now.number = std::clamp(std::round(in("number")), 1.0f, 256.0f);
    now.variety = std::clamp(in("variety"), 0.0f, 1.0f);
    now.fall = std::clamp(in("fall"), 0.0f, 64.0f);
    now.amount = std::clamp(in("amount"), 0.0f, 1.0f);
    now.iris = std::clamp(in("iris"), 0.0f, 1.0f);
    now.orbit = std::clamp(in("orbit"), 0.0f, 16.0f);
    now.twist = in("twist");
    now.spread = in("spread");
    now.starts = std::clamp(mSpec.getParam("starts")->intVal, 1, 8);
    now.shift = placeAt(*this, "center");
    for (int i = 0; i < 3; ++i) if (!std::isfinite(now.shift[i])) now.shift[i] = 0.0f;
    now.from = linkedPlace(*this, "from");
    const double spun = mSpin.at(beat, std::clamp(in("spin"), -64.0f, 64.0f), true) + in("turn") / 360.0;
    now.turn = static_cast<float>((spun - std::floor(spun)) * Ogre::Math::TWO_PI);
    const auto first = mColor->read(), second = mSecond->read();
    now.first = {first.r, first.g, first.b};
    now.second = {second.r, second.g, second.b};
    now.drawing.kind = pick("drawing");
    now.drawing.from = static_cast<int>(now.number);

    // Les coups et les notes, tant que leur lumière voyage encore.
    now.cues.clear();
    if (now.drive == Hit || now.drive == Notes) {
        const float pace = std::max(std::abs(in("speed")), 0.01f);
        const bool travels = now.kind == Run || now.kind == Wave || now.kind == River || now.kind == Drops || (now.kind == Discs && now.ring);
        const float slowest = now.kind == Drops ? 1.0f - now.variety * 0.5f : 1.0f;       // la file la plus lente va aussi jusqu'au bout
        const float life = std::min((travels ? (1.0f + now.size + now.tail + (now.rebound ? 1.0f : 0.0f) + std::abs(now.spread) * static_cast<float>(mGroup.lamps())) / pace / slowest : 0.0f) + now.fall + (now.kind == Fill || now.kind == Checks ? 64.0f : 0.0f), 64.0f);
        const std::size_t most = now.kind == Fill || now.kind == Checks ? 1 : now.kind == Sparkle || now.kind == Discs ? 12 : 32;
        if (now.drive == Hit) mEar.hits(static_cast<LightEar::Family>(pick("hit_by")), life, most, now.cues);
        else mEar.notes(mSpec.getParam("low_note")->intVal, mSpec.getParam("high_note")->intVal, life, now.kind == Fill ? 12 : most, now.cues);
    }
    now.pace = std::abs(in("speed"));
    if (now.kind == Morse)
        if (const auto& words = mSpec.getParam("words")->stringVal; words != mWords || now.code.empty()) now.code = morse(mWords = words);
    hear(beat);
    advance(beat);
    trace();
    now.drawing.moment = now.moment;
}

void LightPatternNode::paint(const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint) {
    if (!isEnabled() || sites.empty() || paint.size() < sites.size()) return;
    const auto share = mGroup.enter(sites);
    if (mNatural) {         // une rangée sans hauteur, une colonne sans largeur : le motif la suit
        const Ogre::Vector3 span = mGroup.high() - mGroup.low();
        mNow.direction = naturalOf(mNow.kind);
        // Dans son propre plan, un appareil n'a pas de profondeur.
        const float thin = 0.02f * std::max({span.x, span.y, span.z});
        const bool each = mNow.plane == Each;
        if (mNow.direction == Height && span.y < thin) mNow.direction = each || span.x >= span.z ? Width : Depth;
        else if (mNow.direction == Width && span.x < thin) mNow.direction = each || span.y >= span.z ? Height : Depth;
    }
    mBrush.paint(mNow, mGroup, share, sites, paint);
}

} // namespace bbfx
