#include "FixtureNode.h"
#include "LitGroup.h"
#include "Placed.h"
#include "../LightLooks.h"
#include "../LightRig.h"
#include "../render/StageField.h"
#include "../../core/Engine.h"
#include "../../core/Language.h"
#include "../../core/Meter.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Stage.h"
#include "../../light/Desk.h"
#include "../../light/DmxReceiver.h"
#include "../../light/DmxUniverses.h"
#include "../../light/FixtureLibrary.h"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <map>
#include <optional>
#include <set>

namespace bbfx {

using light::Does;
using light::kMetre;

namespace {

/// Sa fiche est introuvable : un projecteur simple à quatre canaux, visible et réglable.
const std::shared_ptr<const light::FixtureProfile>& plainLamp() {
    static const auto one = [] {
        auto p = std::make_shared<light::FixtureProfile>();
        p->model = "Plain lamp";
        p->kind = "par";
        p->size = {0.3f, 0.3f, 0.3f};
        p->beam = {25.0f, 25.0f, 0.5f, 0.08f, 5000.0f, 6500.0f};
        light::Mode mode;
        mode.name = "4 channels";
        for (const auto does : {Does::dimmer, Does::red, Does::green, Does::blue}) mode.channels.emplace_back().does = does;
        p->modes.push_back(std::move(mode));
        return std::shared_ptr<const light::FixtureProfile>(std::move(p));
    }();
    return one;
}

float most(const Ogre::Vector3& c) { return std::max({c.x, c.y, c.z}); }

Ogre::Vector3 linear(const Ogre::Vector3& c) { return {light::lightFor(c.x), light::lightFor(c.y), light::lightFor(c.z)}; }

Ogre::Quaternion turned(const Ogre::Vector3& degrees) {
    return Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
         * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z);
}

/// Les nœuds d'appareils que conduit cette couche, dans l'ordre des liens.
const std::vector<const FixtureNode*>& targetsOf(const AnimationNode& layer) {
    struct Known { unsigned long changes = ~0ul; std::map<const AnimationNode*, std::vector<const FixtureNode*>> targets; };
    static Known known;
    const auto* animator = Animator::instance();
    if (known.changes != animator->getChanges()) {
        known.changes = animator->getChanges();
        known.targets.clear();
        for (const auto& link : animator->getLinks())
            if (link.toPort == "light")
                if (const auto* to = dynamic_cast<const FixtureNode*>(animator->getRegisteredNode(link.toNode))) {
                    auto& list = known.targets[animator->getRegisteredNode(link.fromNode)];
                    if (std::find(list.begin(), list.end(), to) == list.end()) list.push_back(to);
                }
    }
    return known.targets[&layer];
}

/// Rang du premier appareil d'un nœud parmi tous ceux d'une couche dans cette scène, et leur nombre.
std::pair<int, int> rankIn(const AnimationNode& layer, const FixtureNode& node, const Stage* scene) {
    int first = -1, all = 0;
    for (const auto* one : targetsOf(layer)) {
        if (one == &node) first = all;
        else if (!LitGroup::counts(*one, scene)) continue;
        all += one->rankCount();
    }
    return first < 0 ? std::pair{0, node.rankCount()} : std::pair{first, all};
}

constexpr std::size_t kTints = 33;
constexpr float kPlainCandela = 20000.0f;            // un projecteur ordinaire, ouvert à 25 degrés
constexpr float kPanelAir = 0.5f;                    // un mur de cellules face au public ne se noie pas dans sa propre brume
constexpr float kTile = 0.81f;                       // mètres carrés d'une dalle de 15 × 15 LED tous les 60 mm : la mesure des panneaux

} // namespace

FixtureNode::FixtureNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene), mProfile(plainLamp()), mMode(&plainLamp()->modes.front()) {
    NodeSettings(*this, mSpec)
        .choice("profile", "Fixture", "bbfx/beam-head", {}, "The model of every lamp of this node")
        .choice("mode", "Mode", "", {}, "Its channel mode, as it is set on the real lamp")
        .count("count", "Lamps", 6, 1, kMostLamps)
        .choice("layout", "Layout", "line", light::layoutNames())
        .choice("facing", "Facing", "down", light::facingNames(), "Where the lamps look at rest")
        .toggle("on_end", "On end", false, "Every lamp makes a quarter turn about its light: tubes and bars stand up instead of lying along the line")
        .count("columns", "Columns", 0, 0, 64, "Grid and wall. 0: as square as possible")
        .place("position", {0.0f, 60.0f, 0.0f})
        .place("rotation", Ogre::Vector3::ZERO, "Turns the whole rig, in degrees")
        .number("spacing", "Spacing", 1.0f, -10.0f, 10.0f, "Metres from one lamp to the next. 0: edge to edge. Below 0: the first lamp at the other end")
        .choice("order", "Lamp order", "forward", light::orderNames(), "Which lamp starts first: for the patterns, the figures and the flashes that run from lamp to lamp")
        .number("row_spacing", "Row spacing", 0.0f, 0.0f, 10.0f, "Grid and wall: metres from one row to the next. 0: as the spacing")
        .link("target", "Link an object here: every lamp points at it")
        .link("light", "Link light patterns, pictures and groups here: they color the lamps, in the order of the links")
        .number("dimmer", "Dimmer", 1.0f, 0.0f, 1.0f)
        .color("color", "Color", Ogre::ColourValue::White, "A lamp without color mixing shows the nearest color it has")
        .number("pan", "Pan", 0.0f, -270.0f, 270.0f, "Degrees")
        .number("tilt", "Tilt", 0.0f, -135.0f, 135.0f, "Degrees. Facing down: towards the front. Facing front: up")
        .number("fan", "Fan", 0.0f, -180.0f, 180.0f, "Opens the beams from the first lamp to the last, in degrees")
        .number("twist", "Twist per lamp", 0.0f, -180.0f, 180.0f, "Degrees each lamp turns about the line of the rig, more than the one before")
        .choice("figure", "Figure", "none", light::figureNames(), "Moving heads: the movement they draw")
        .number("figure_size", "Figure size", 20.0f, 0.0f, 90.0f, "Degrees on each side")
        .number("speed", "Speed", 0.25f, 0.0f, 4.0f, "Figures per beat. The lamps never turn faster than the real ones")
        .number("spread", "Offset per lamp", 1.0f, 0.0f, 4.0f, "0: every lamp does the same thing at the same time")
        .number("phase", "Phase", 0.0f, 0.0f, 1.0f, "Moves it ahead by this share of a turn: link an LFO or a sequencer")
        .number("zoom", "Zoom", 0.25f, 0.0f, 1.0f, "0: the narrowest beam. 1: the widest")
        .number("focus", "Focus", 0.5f, 0.0f, 1.0f, "0.5: sharp")
        .number("strobe", "Strobe", 0.0f, 0.0f, 25.0f, "Flashes per second, held under the flash limit of the desk. 0: steady light")
        .number("gobo", "Gobo", 0.0f, 0.0f, 16.0f, "Number of the pattern cut into the beam. 0: none")
        .number("gobo_turn", "Gobo rotation", 0.0f, -2.0f, 2.0f, "Turns per second")
        .number("prism", "Prism", 0.0f, 0.0f, 2.0f, "Number of the prism. 0: none")
        .number("prism_turn", "Prism rotation", 0.0f, -2.0f, 2.0f, "Turns per second")
        .number("frost", "Frost", 0.0f, 0.0f, 1.0f, "Softens the edge of the beam")
        .number("air", "Beam", 1.0f, 0.0f, 4.0f, "How much of the beam shows in the air")
        .number("afterglow", "Afterglow", 0.0f, 0.0f, 3.0f, "Seconds a lamp takes to go out, on the picture and on the real one. 0: as fast as it can")
        .toggle("shadow", "Shadows", false, "The strongest beams of the scene cast shadows")
        .choice("source", "Source", "show", {"show", "network"}, "network: a lighting desk or another program drives these lamps through DMX")
        .count("universe", "Universe", 1, 1, 63999, "DMX universe of the project")
        .count("channel", "Channel", 0, 0, 512, "First channel of the first lamp. 0: right after the other lamps");
    ParamDef taken;
    taken.name = "addresses";
    taken.label = "Addresses";
    taken.type = ParamType::STRING;
    taken.readOnly = true;
    taken.tooltip = "Channels these lamps use, universe.channel";
    mSpec.addParam(taken);
    ParamDef signal;
    signal.name = "signal";
    signal.label = "Signal";
    signal.type = ParamType::STRING;
    signal.readOnly = signal.hidden = true;
    signal.tooltip = "What arrives from the network for these lamps";
    mSpec.addParam(signal);
    ParamDef blackout;
    blackout.name = "blackout";
    blackout.label = "Blackout";
    blackout.type = ParamType::STRING;
    blackout.readOnly = blackout.hidden = true;
    blackout.tooltip = "What a blackout of the desk does to these lamps";
    mSpec.addParam(blackout);
    for (const char* open : {"profile", "mode"}) mSpec.getParam(open)->open = true;
    addOutput(new AnimationPort("level", 0.0f));
    addOutput(new AnimationPort("channels", 0.0f));
    setPortTooltip("level", "Light of the lamps right now, from 0 to 1");
    setPortTooltip("channels", "How many DMX channels these lamps use");
    setParamSpec(&mSpec);
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    if (!mScene) return;
    mBodies = std::make_unique<FixtureBodies>(*mScene);
    if (auto* place = mBodies->getNode()) Meter::own(*place, *this);
}

FixtureNode::~FixtureNode() { cleanup(); }

void FixtureNode::cleanup() {
    if (!mScene) return;
    if (mListed) std::erase(Engine::instance()->settingOf(mScene).lights, &mOutput);
    mListed = false;
    mOutput.clear();
    mBodies.reset();
    mScene = nullptr;
}

void FixtureNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    mOutput.shown = isShown();
    if (mBodies) mBodies->show(isShown());
    if (en) return;
    startOver();
    mGoesOut = mComesIn = false;
}

bool FixtureNode::isOnPicture() const {
    const auto& home = getStage();
    const auto& mix = Stages::instance().getMix();
    return !home || home == mix.to || (home == mix.from && mix.part() < 1.0f);
}

void FixtureNode::startOver() {
    mFresh = true;
    mLeavingStates.clear();
}

void FixtureNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    mOutput.shown = isShown();
    if (mBodies) mBodies->show(isShown());
}

void FixtureNode::restartAt(double) {
    startOver();
    for (auto* pace : {&mPace, &mRoam, &mGoboPace, &mPrismPace}) pace->restart();
    mFlashers.clear();
    mGoboSpins.clear();
    mPrismSpins.clear();
}

void FixtureNode::holdShown(bool goesOut) {
    mGoesOut = goesOut;
    // Seulement ce qui a déjà été montré, et par le show : un nœud neuf arrive tout de suite.
    if (mFresh || mSpec.getParam("source")->stringVal == "network" || !isOnPicture()) { mLeavingStates.clear(); return; }
    mComesIn = false;
    mLeavingStates = mPlainStates.empty() ? mStates : mPlainStates;
    mLeavingCells = mPlainStates.empty() ? mCells : mPlainCells;
    mLeavingAirs = mAirs;
    // Le nombre d'appareils a pu changer depuis la dernière image.
    const auto known = std::min({mLeavingStates.size(), mLeavingCells.size() / static_cast<std::size_t>(std::max(mProfile->cells.count(), 1)), mLeavingAirs.size()});
    mLeavingStates.resize(known);
}

float FixtureNode::arrived(int lamp, const Ogre::Vector3& place) {
    if (mLeavingStates.empty()) return 1.0f;
    const auto& looks = LightLooks::instance();
    if (!looks.isCrossing()) {
        mLeavingStates.clear();
        return 1.0f;
    }
    return lamp < static_cast<int>(mLeavingStates.size()) ? looks.partAt(place) : 1.0f;     // ajoutée depuis, elle y est déjà
}

// ── Fiche et accroches ───────────────────────────────────────────────────────

void FixtureNode::takeProfile() {
    auto& library = light::FixtureLibrary::instance();
    auto* wanted = mSpec.getParam("profile");
    auto* mode = mSpec.getParam("mode");
    // La même fiche n'est redemandée que si la bibliothèque a changé : liste enfin lue, fiche retouchée ou importée.
    if (library.isReady() && mListedAt != library.version()) {
        mListedAt = library.version();
        mWanted.clear();
        wanted->choices.clear();
        for (const auto& entry : library.entries()) wanted->choices.push_back(entry.id);
    }
    if (wanted->stringVal != mWanted || !mSignal.footprint()) {
        std::string error;
        auto found = library.get(wanted->stringVal, &error);
        mKnown = found != nullptr;
        if (!found) found = plainLamp();
        setErrorText(mKnown ? "" : error.empty() ? trWith("Fixture not found: {}. A plain lamp stands in", wanted->stringVal) : error);
        mProblem.clear();
        mWanted = wanted->stringVal;
        if (found != mProfile || !mSignal.footprint()) {
            mProfile = std::move(found);
            mMode = nullptr;
            startOver();
            mMounts.clear();
            mGoboLayers.clear();
            const auto& names = StageField::goboNames();
            for (const auto& gobo : mProfile->gobos) {
                const auto at = std::find(names.begin(), names.end(), gobo);
                mGoboLayers.push_back(at == names.end() ? 0 : static_cast<int>(at - names.begin()));
            }
            if (mBodies) mBodies->take(mProfile->body);
        }
    }
    if (mMode && mMode->name == mode->stringVal) return;
    const auto* chosen = light::modeOf(*mProfile, mode->stringVal);
    if (!chosen) chosen = &plainLamp()->modes.front();
    // Un projet sans la fiche garde le nom de son mode : il servira le jour où elle revient.
    if (mKnown) {
        mode->choices.clear();
        for (const auto& one : mProfile->modes) mode->choices.push_back(one.name);
        mode->stringVal = chosen->name;
    }
    if (chosen == mMode) return;
    mMode = chosen;
    mSignal = light::FixtureSignal(*mProfile, *mMode);
    // Certains petits effets n'ont ni gradateur, ni couleur, ni obturateur : autant le dire avant le premier noir.
    const std::vector<Ogre::Vector3> full(static_cast<std::size_t>(std::max(mProfile->cells.count(), 1)), Ogre::Vector3::UNIT_SCALE);
    mSignal.encode({}, full.data(), mValues);
    mSpec.getParam("blackout")->hidden = std::ranges::any_of(mValues, &light::FixtureSignal::Value::intensity);
    // Une lampe à filament, ou un blanc chaud qui l'imite, rougit en baissant.
    mTints.clear();
    if (mSignal.isWhiteOnly()) {
        const auto& beam = mProfile->beam;
        const bool warm = beam.warmUp > 0.0f || beam.temperature < 3500.0f;
        for (std::size_t i = 0; i < kTints; ++i) {
            const float level = static_cast<float>(i) / static_cast<float>(kTints - 1);
            mTints.push_back(linear(light::whiteOf(beam.temperature * (warm ? 0.7f + 0.3f * std::sqrt(level) : 1.0f))));
        }
    }
    hideUseless();
}

void FixtureNode::hideUseless() {
    const auto& profile = *mProfile;
    const bool gobos = !profile.gobos.empty(), moving = profile.isMoving();
    const std::pair<const char*, bool> useful[] = {
        {"color", !mSignal.isWhiteOnly()}, {"zoom", profile.beam.wide > profile.beam.narrow}, {"focus", gobos || mSignal.has(Does::focus)},
        {"gobo", gobos}, {"gobo_turn", mSignal.has(Does::goboTurn)}, {"prism", mSignal.prisms() > 0}, {"prism_turn", mSignal.has(Does::prismTurn)},
        {"frost", mSignal.has(Does::frost)}, {"figure", moving}, {"figure_size", moving}, {"speed", moving}, {"spread", moving}, {"phase", moving}};
    for (const auto& [name, use] : useful) mSpec.getParam(name)->hidden = !use;
}

int FixtureNode::lampCount() const { return std::clamp(std::min(mSpec.getParam("count")->intVal, mAllowed), 0, kMostLamps); }

const std::vector<light::CellSite>& FixtureNode::sites() const {
    // Demandées par une couche avant le premier calcul : la place au repos.
    if (mSites.empty()) {
        auto& self = const_cast<FixtureNode&>(*this);
        self.prepare();
        self.move(0.0f, false);
    }
    return mSites;
}

FixtureNode::Asked FixtureNode::asked() const {
    return {mProfile.get(), mMode->name, std::clamp(mSpec.getParam("count")->intVal, 1, kMostLamps), std::max(mSpec.getParam("universe")->intVal, 1),
            std::clamp(mSpec.getParam("channel")->intVal, 0, 512)};
}

void FixtureNode::prepare() {
    takeProfile();
    const auto rank = [&](const char* name, const std::vector<std::string>& names) {
        const auto at = std::find(names.begin(), names.end(), mSpec.getParam(name)->stringVal);
        return at == names.end() ? 0 : static_cast<int>(at - names.begin());
    };
    const auto wanted = asked();
    if (!(wanted == mAsked)) {
        mAsked = wanted;
        sPatched = ~0ul;
    }
    patchAll();
    const int count = lampCount();
    const light::Arrangement how{rank("layout", light::layoutNames()), rank("facing", light::facingNames()), count, std::max(mSpec.getParam("columns")->intVal, 0),
                                 valueOf(*this, "spacing"), std::max(valueOf(*this, "row_spacing"), 0.0f), mSpec.getParam("on_end")->boolVal};
    if (mMounts.empty() || !(how == mHow)) {
        if (how.facing != mHow.facing || how.layout != mHow.layout || how.onEnd != mHow.onEnd) mFresh = true;      // accroché autrement : les moteurs n'ont pas à y aller
        mHow = how;
        mMounts = count > 0 ? light::hang(*mProfile, how) : std::vector<light::Mount>();
        mSpec.getParam("columns")->hidden = mSpec.getParam("row_spacing")->hidden = how.layout != 2 && how.layout != 6;
    }
    const auto lamps = static_cast<std::size_t>(count);
    // Un nœud que le graphe ne connaît pas encore : l'adresse demandée, sans regarder les autres.
    for (std::size_t i = mAddresses.size(); i < std::max(lamps, std::size_t{1}); ++i) mAddresses.push_back(light::addressOf(*mMode, static_cast<int>(i), {wanted.universe, std::max(wanted.channel, 1)}));
    if (const int order = rank("order", light::orderNames()); order != mOrder || mRanks.size() != lamps) {
        mOrder = order;
        mRanks = light::ranked(order, count);
        mPlaces = light::withoutGaps(mRanks, mPlaceCount);
    }
    if (mPans.size() != lamps) {            // les nouveaux venus sont déjà en place ; les autres ne bougent pas pour autant
        mNewFrom = std::min(mNewFrom, static_cast<int>(mPans.size()));
        mPans.resize(lamps);
        mTilts.resize(lamps);
        mAimed.resize(lamps);
        mStates.resize(lamps);
        mPoses.resize(lamps);
        mSites.clear();
    }
}

// ── Adresses ─────────────────────────────────────────────────────────────────

bool FixtureNode::isAddressed() const { return mAsked.channel > 0; }

const std::vector<light::Address>& FixtureNode::getAddresses() const {
    if (mAddresses.empty()) const_cast<FixtureNode&>(*this).prepare();
    return mAddresses;
}

std::vector<light::FixtureProfile> FixtureNode::profilesInUse() {
    std::vector<light::FixtureProfile> out;
    std::set<std::string> seen;
    for (auto* node : Animator::instance()->nodesOf<FixtureNode>()) {
        node->takeProfile();
        if (node->mKnown && seen.insert(node->mWanted).second) {
            out.push_back(*node->mProfile);
            out.back().id = node->mWanted;
        }
    }
    return out;
}

/// Les canaux déjà pris, par univers.
class Taken {
public:
    bool isFree(const light::Address& at, int size) const {
        const auto page = mPages.find(at.universe);
        if (page == mPages.end()) return true;
        for (int c = at.channel; c < at.channel + size && c <= 512; ++c) if (page->second[static_cast<std::size_t>(c - 1)]) return false;
        return true;
    }
    void take(const light::Address& at, int size) {
        auto& page = mPages[at.universe];
        for (int c = at.channel; c < at.channel + size && c <= 512; ++c) page.set(static_cast<std::size_t>(c - 1));
    }
    /// Le canal qui suit le dernier pris de cet univers.
    light::Address after(int universe) const {
        for (auto page = mPages.find(universe); page != mPages.end(); page = mPages.find(++universe)) {
            int last = 512;
            while (last > 0 && !page->second[static_cast<std::size_t>(last - 1)]) --last;
            if (last < 512) return {universe, last + 1};    // plein jusqu'au bout : on regarde le suivant
        }
        return {universe, 1};
    }
private:
    std::map<int, std::bitset<512>> mPages;
};

unsigned long FixtureNode::sPatched = ~0ul;

void FixtureNode::patchAll() {
    // Un nœud ajouté, retiré ou renommé, une fiche, un nombre ou une adresse : tout le parc se range à nouveau.
    auto* animator = Animator::instance();
    if (!animator || sPatched == animator->getChanges()) return;
    sPatched = animator->getChanges();
    const auto& nodes = animator->nodesOf<FixtureNode>();
    for (auto* node : nodes) {
        if (node->mAsked.profile) continue;
        node->takeProfile();
        node->mAsked = node->asked();
    }
    // Le même matériel sert dans toutes les scènes : chacune compte ses adresses à part, après celles du décor commun.
    std::map<const Stage*, std::vector<FixtureNode*>> scenes;
    for (auto* node : nodes) scenes[node->getStage().get()].push_back(node);
    if (scenes.empty()) return;
    Taken shared;
    int sharedLamps = 0;
    const auto arrange = [&](const std::vector<FixtureNode*>& group, Taken& taken, int& lamps) {
        for (auto* node : group) {
            const int left = std::max(kMostInScene - lamps, 0);
            node->mAllowed = std::min(node->mAsked.count, left);
            lamps += node->mAllowed;
        }
        const auto settle = [&](FixtureNode& node, const light::Address& first) {
            const int size = node.mMode->footprint();
            node.mAddresses.clear();
            for (int i = 0; i < std::max(node.mAllowed, 1); ++i) {
                node.mAddresses.push_back(light::addressOf(*node.mMode, i, first));
                if (i < node.mAllowed) taken.take(node.mAddresses.back(), size);
            }
        };
        for (auto* node : group) if (node->mAsked.channel > 0) settle(*node, {node->mAsked.universe, node->mAsked.channel});
        for (auto* node : group) {
            if (node->mAsked.channel > 0) continue;
            const int size = node->mMode->footprint();
            auto first = taken.after(node->mAsked.universe);
            for (int tries = 0; tries < 256; ++tries) {
                bool free = first.channel + size - 1 <= 512;
                for (int i = 0; free && i < node->mAllowed; ++i) free = taken.isFree(light::addressOf(*node->mMode, i, first), size);
                if (free) break;
                first = taken.after(first.universe + 1);
            }
            settle(*node, first);
        }
        for (auto* node : group) {
            std::string text;
            const auto write = [](const light::Address& a, int last) { return std::to_string(a.universe) + "." + std::to_string(a.channel + last); };
            if (node->mAllowed > 0) text = write(node->mAddresses.front(), 0) + " - " + write(node->mAddresses.back(), node->mMode->footprint() - 1);
            if (node->mAllowed < node->mAsked.count) text += (text.empty() ? "" : ", ") + trWith("only {} lamps out of {}: a scene holds {}", node->mAllowed, node->mAsked.count, kMostInScene);
            node->mSpec.getParam("addresses")->stringVal = text;
        }
    };
    if (const auto common = scenes.find(nullptr); common != scenes.end()) arrange(common->second, shared, sharedLamps);
    for (const auto& [stage, group] : scenes) {
        if (!stage) continue;
        auto taken = shared;
        int lamps = sharedLamps;
        arrange(group, taken, lamps);
    }
}

// ── Une image ────────────────────────────────────────────────────────────────

void FixtureNode::update() {
    if (!mScene) return;
    const auto* time = RootTimeNode::instance();
    const float passed = time ? time->getOutputs().at("dt")->getValue() : 0.0f, seconds = std::isfinite(passed) ? std::clamp(passed, 0.0f, 0.25f) : 0.0f;
    // Sa scène dormait, ou se prépare hors de l'image : rien à suivre de ce qu'il montrait autrefois.
    const auto image = Animator::instance()->getFrame();
    const bool seen = isOnPicture();
    if (!seen || image > mLastImage + 1) startOver();
    if (seen) mLastImage = image;
    prepare();
    const auto cells = mStates.size() * static_cast<std::size_t>(std::max(mProfile->cells.count(), 1));
    mCells.resize(cells);
    const bool network = mSpec.getParam("source")->stringVal == "network";
    mSpec.getParam("signal")->hidden = !network;
    if (auto* lit = mSpec.getParam("blackout"); !lit->hidden) lit->stringVal = tr("Nothing in this mode turns the lamp off: a blackout leaves it lit");
    if (network) askNetwork();
    move(seconds, network);
    if (!network) {
        askShow(seconds);
        if (const float weight = light::DmxUniverses::sceneShare(); weight > 0.0f) give(weight);
    }
    light(seconds);
    if (mKnown && mBodies) {        // un modèle qui manque, ou trop de LED pour l'image
        auto problem = mBodies->getProblem();
        if (problem.empty() && mScene && Engine::instance()->settingOf(mScene).refusedLights > 0) problem = tr("This scene lights more LEDs than BBFx can draw: some fixtures stay dark");
        if (problem != mProblem) setErrorText(mProblem = problem);
    }
    const int shared = std::max(mMode->shared, 1), groups = (static_cast<int>(mStates.size()) + shared - 1) / shared;
    getOutputs().at("channels")->setValue(static_cast<float>(mMode->footprint() * groups));
    if (!mListed) {
        Engine::instance()->settingOf(mScene).lights.push_back(&mOutput);
        mListed = true;
    }
    mFresh = false;
    mNewFrom = kMostLamps;
}

/// Où regarde chaque appareil. `told` : une console a déjà dit le panoramique et la bascule.
void FixtureNode::move(float seconds, bool told) {
    const auto position = placeAt(*this, "position");
    const auto turn = turned(placeAt(*this, "rotation"));
    const auto& profile = *mProfile;
    const auto& moves = profile.moves;
    const bool moving = profile.isMoving(), yoked = moving || !profile.body.yoke.empty();
    const auto target = linkedPlace(*this, "target");
    const float pan = valueOf(*this, "pan"), tilt = valueOf(*this, "tilt"), fan = valueOf(*this, "fan"), twist = valueOf(*this, "twist");
    const auto& figures = light::figureNames();
    const int figure = moving ? static_cast<int>(std::find(figures.begin(), figures.end(), mSpec.getParam("figure")->stringVal) - figures.begin()) % static_cast<int>(figures.size()) : 0;
    const float size = valueOf(*this, "figure_size"), speed = valueOf(*this, "speed"), spread = valueOf(*this, "spread"), phase = valueOf(*this, "phase");
    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    // Les figures se répètent à chaque tour, sauf les places tirées au sort.
    const double turns = (figure == 5 ? mRoam.at(beat, speed) : mPace.at(beat, speed, true)) + phase;
    // Un noir n'agite pas les moteurs : ils attendent où ils sont.
    const bool still = !told && light::Desk::instance().blackout;
    const float drop = (profile.body.yokeDrop + profile.body.headDrop) * kMetre * std::max(profile.body.scale, 0.0f);
    // Un panneau plat tourné vers le haut est couché au sol : il touche sa position, sans l'étrier qui le pendait à un pont.
    const bool flat = profile.kind == "matrix" && !yoked && !profile.body.head.empty();
    const float panSpeed = moves.pan > 0.0f ? moves.pan / std::max(moves.panSeconds, 0.05f) : 0.0f, tiltSpeed = moves.tilt > 0.0f ? moves.tilt / std::max(moves.tiltSeconds, 0.05f) : 0.0f;

    const int columns = std::max(profile.cells.columns, 1), rows = std::max(profile.cells.rows, 1), perLamp = columns * rows, lamps = static_cast<int>(mStates.size());
    const float across = profile.cells.across * kMetre, down = profile.cells.down * kMetre;
    mSites.resize(mStates.size() * static_cast<std::size_t>(perLamp));
    if (mRankedOf >= 0) mRankedOf = -1;
    for (int i = 0; i < lamps; ++i) {
        const auto at = static_cast<std::size_t>(i);
        const auto& mount = mMounts[at];
        auto& state = mStates[at];
        auto& pose = mPoses[at];
        const bool fresh = mFresh || i >= mNewFrom;
        auto base = mount.base;
        if (twist != 0.0f) base = Ogre::Quaternion(Ogre::Degree(twist * (static_cast<float>(i) - static_cast<float>(lamps - 1) * 0.5f)), mount.line) * base;
        const float open = fan * (mount.across - 0.5f);
        const bool fanned = open != 0.0f && mount.fanAxis != Ogre::Vector3::ZERO;
        const Ogre::Quaternion opened = fanned ? Ogre::Quaternion(Ogre::Degree(open), mount.fanAxis) : Ogre::Quaternion::IDENTITY;
        pose.place = position + turn * mount.place;
        pose.laid = flat && (mount.base * Ogre::Vector3::NEGATIVE_UNIT_Y).y > 0.99f;
        const auto pivotOf = [&](const Ogre::Quaternion& whole) { return pose.laid ? pose.place : pose.place - whole * Ogre::Vector3(0.0f, drop, 0.0f); };
        if (moving) {
            pose.base = turn * base;
            if (told) mAimed[at] = state.pan;
            else if (!still || fresh) {
                float wantedPan = pan, wantedTilt = mount.tilt + mount.tiltWay * tilt;
                const float since = fresh ? pan : mAimed[at];
                if (target) {
                    const auto way = *target - pivotOf(pose.base);
                    if (way.squaredLength() > 1e-6f) std::tie(wantedPan, wantedTilt) = light::aimed(pose.base.Inverse() * way.normalisedCopy(), since, moves);
                } else if (fanned) std::tie(wantedPan, wantedTilt) = light::aimed(base.Inverse() * (opened * (base * light::wayOf(wantedPan, wantedTilt))), since, moves);
                mAimed[at] = wantedPan;         // sans la figure, qui s'y ajouterait à chaque image
                const auto [panMore, tiltMore] = light::figureAt(figure, turns - static_cast<double>(spread) * mRanks[at] / std::max(lamps, 1), i, size, wantedTilt);
                state.pan = std::clamp(wantedPan + panMore, -moves.pan * 0.5f, moves.pan * 0.5f);
                state.tilt = std::clamp(wantedTilt + tiltMore, -moves.tilt * 0.5f, moves.tilt * 0.5f);
                if (float part = arrived(i, pivotOf(pose.base)); part < 1.0f) {
                    const auto& left = mLeavingStates[at];
                    if (mGoesOut) part = 0.0f;
                    state.pan = left.pan + (state.pan - left.pan) * part;
                    state.tilt = left.tilt + (state.tilt - left.tilt) * part;
                }
            }
            if (fresh) { mPans[at].jump(state.pan); mTilts[at].jump(state.tilt); }
            else { mPans[at].go(state.pan, panSpeed, seconds); mTilts[at].go(state.tilt, tiltSpeed, seconds); }
            pose.pan = mPans[at].at;
            pose.tilt = mTilts[at].at;
        } else {
            // Orienté à la main au montage : rien ne tourne, rien n'est envoyé.
            const bool upright = mount.tiltWay < 0.0f;
            pose.pan = yoked ? pan : 0.0f;
            pose.tilt = mount.tilt + mount.tiltWay * tilt;
            if (!yoked && pan != 0.0f) {
                const Ogre::Quaternion spin(Ogre::Degree(pan), Ogre::Vector3::UNIT_Y);
                base = upright ? spin * base : base * spin;
            }
            if (fanned) base = opened * base;
            pose.base = turn * base;
            if (target) {
                const auto way = (*target - pivotOf(pose.base)).normalisedCopy();
                if (!way.isZeroLength() && yoked) std::tie(pose.pan, pose.tilt) = light::aimed(pose.base.Inverse() * way, 0.0f, moves);
                else if (!way.isZeroLength()) {
                    auto right = (turn * (upright ? Ogre::Vector3::UNIT_Y : Ogre::Vector3::NEGATIVE_UNIT_Z)).crossProduct(way);
                    if (right.squaredLength() < 1e-6f) right = turn * Ogre::Vector3::UNIT_X;
                    right.normalise();
                    pose.base = Ogre::Quaternion(-right, -way, -way.crossProduct(right));
                    if (mHow.onEnd) pose.base = Ogre::Quaternion(Ogre::Degree(90.0f), way) * pose.base;
                    pose.pan = pose.tilt = 0.0f;
                }
            }
        }

        // Les cellules, l'appareil vu de face.
        Ogre::Vector3 lens, way, up;
        FixtureBodies::aim(profile.body, pose, lens, way, up);
        auto* site = &mSites[at * static_cast<std::size_t>(perLamp)];
        if (perLamp == 1) {
            // Une lyre ne change pas de place en tournant : le point qui la désigne reste sur son axe.
            *site = {pivotOf(pose.base), 0.5f, mPlaces[at], mPlaceCount, 0, 1, 1};
            continue;
        }
        const auto right = up.crossProduct(way);
        const auto corner = lens - right * (static_cast<float>(columns - 1) * 0.5f * across) + up * (static_cast<float>(rows - 1) * 0.5f * down);
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < columns; ++c, ++site)
                *site = {corner + right * (static_cast<float>(c) * across) - up * (static_cast<float>(r) * down),
                         columns >= rows ? (columns > 1 ? static_cast<float>(c) / static_cast<float>(columns - 1) : 0.5f) : static_cast<float>(r) / static_cast<float>(rows - 1),
                         mPlaces[at], mPlaceCount, r * columns + c, columns, rows};
    }
    if (mBodies) mBodies->place(mPoses);
}

/// Garde dans `kept` une lumière qui monte vite et s'éteint en `seconds` environ. Une cellule ajoutée montre tout de suite la sienne.
static void linger(std::vector<Ogre::Vector3>& kept, std::vector<Ogre::Vector3>& shown, float seconds, float passed, bool fresh) {
    if (fresh) kept.clear();
    const auto known = std::min(kept.size(), shown.size());
    kept.resize(shown.size());
    std::copy(shown.begin() + static_cast<std::ptrdiff_t>(known), shown.end(), kept.begin() + static_cast<std::ptrdiff_t>(known));
    const float fall = std::exp(-passed * 2.3f / seconds), rise = std::exp(-passed * 5.0f / seconds);
    for (std::size_t i = 0; i < known; ++i) {
        for (int k = 0; k < 3; ++k) {
            const float part = shown[i][k] > kept[i][k] ? rise : fall;
            kept[i][k] = shown[i][k] + (kept[i][k] - shown[i][k]) * part;
        }
        if (most(kept[i]) < 0.002f && most(shown[i]) <= 0.0f) kept[i] = Ogre::Vector3::ZERO;
        shown[i] = kept[i];
    }
}

void FixtureNode::paintFor(const std::shared_ptr<Stage>& scene, std::vector<light::CellPaint>& paint) {
    const StageScope scope(scene);
    for (auto* source : Animator::instance()->getSourceNodes(getInputs().at("light"))) {
        auto* layer = dynamic_cast<light::LightLayer*>(source);
        // Une couche colore les appareils de sa scène, et ceux du décor commun tant que sa scène est à l'image.
        if (!layer || !source->isEnabled() || (source->getStage() && source->getStage() != scene)) continue;
        const auto [first, all] = rankIn(*source, *this, scene.get());
        if (first == 0 && all == mPlaceCount) { layer->paint(mSites, paint); continue; }
        // Une couche qui conduit plusieurs nœuds compte leurs appareils à la suite.
        if (mRankedOf != all || mRankedFrom != first || mRanked.size() != mSites.size()) {
            mRanked = mSites;
            for (auto& site : mRanked) { site.lamp += first; site.lamps = all; }
            mRankedFrom = first;
            mRankedOf = all;
        }
        layer->paint(mRanked, paint);
    }
}

void FixtureNode::askShow(float seconds) {
    const auto& desk = light::Desk::instance();
    const auto asked = mColor->read();
    const light::CellPaint plain{Ogre::Vector3(asked.r, asked.g, asked.b), 1.0f};
    const auto& mix = Stages::instance().getMix();
    const auto& home = getStage();
    mPaint.assign(mSites.size(), plain);
    paintFor(home ? home : mix.to, mPaint);
    // Pendant un passage, une lampe du décor commun va de ce que lui donne une scène à ce que lui donne l'autre.
    const auto ofScene = [](const AnimationNode* source) {
        return source->getStage() || std::ranges::any_of(targetsOf(*source), [](const FixtureNode* one) { return one->getStage() != nullptr; });
    };
    if (const float part = home ? 1.0f : mix.part(); part < 1.0f && std::ranges::any_of(Animator::instance()->getSourceNodes(getInputs().at("light")), ofScene)) {
        mPaintBefore.assign(mSites.size(), plain);
        paintFor(mix.from, mPaintBefore);
        light::blend(1, part, mPaint.data(), mPaintBefore.data(), mPaint.size());
        mPaint.swap(mPaintBefore);
    }

    const auto& profile = *mProfile;
    const int perLamp = std::max(profile.cells.count(), 1), shared = std::max(mMode->shared, 1);
    const float dimmer = std::clamp(valueOf(*this, "dimmer"), 0.0f, 1.0f), afterglow = std::max(valueOf(*this, "afterglow"), 0.0f);
    float strobe = std::max(valueOf(*this, "strobe"), 0.0f);
    strobe = desk.flashes(strobe);
    light::LampState common;
    common.zoom = std::clamp(valueOf(*this, "zoom"), 0.0f, 1.0f);
    common.focus = std::clamp(valueOf(*this, "focus"), 0.0f, 1.0f);
    common.frost = mSignal.has(Does::frost) ? std::clamp(valueOf(*this, "frost"), 0.0f, 1.0f) : 0.0f;
    common.gobo = std::clamp(static_cast<int>(std::lround(valueOf(*this, "gobo"))), 0, static_cast<int>(profile.gobos.size()));
    common.goboTurn = mSignal.has(Does::goboTurn) ? valueOf(*this, "gobo_turn") : 0.0f;
    common.prism = std::clamp(static_cast<int>(std::lround(valueOf(*this, "prism"))), 0, mSignal.prisms());
    common.prismTurn = mSignal.has(Does::prismTurn) ? valueOf(*this, "prism_turn") : 0.0f;
    common.strobe = mSignal.flashesFor(strobe);         // ce que l'appareil sait vraiment tenir : l'image ne ment pas sur lui
    common.level = dimmer;
    const auto* time = RootTimeNode::instance();
    const double moment = time ? time->getTotalTime() : 0.0;
    mGoboTurned = static_cast<float>(std::fmod(mGoboPace.at(moment, common.goboTurn, true), 1.0)) * Ogre::Math::TWO_PI;
    mPrismTurned = static_cast<float>(std::fmod(mPrismPace.at(moment, common.prismTurn, true), 1.0)) * Ogre::Math::TWO_PI;
    const bool located = desk.located == getName(), blinking = !mSignal.hasStrobe();
    const auto& looks = LightLooks::instance();
    if (!looks.isCrossing()) mGoesOut = mComesIn = false;
    bool masked = located || desk.flash;
    for (std::size_t i = 0; i < mStates.size(); ++i) {
        auto& state = mStates[i];
        const float pan = state.pan, tilt = state.tilt;
        state = common;
        state.pan = pan;
        state.tilt = tilt;
        auto* cells = &mCells[i * static_cast<std::size_t>(perLamp)];
        // Des appareils qui lisent les mêmes canaux montrent la même chose : le premier parle pour eux.
        const auto* paint = &mPaint[i / static_cast<std::size_t>(shared) * static_cast<std::size_t>(shared) * static_cast<std::size_t>(perLamp)];
        Ogre::Vector3 hue = Ogre::Vector3::ZERO;
        for (int c = 0; c < perLamp; ++c) {
            hue += paint[c].color;
            cells[c] = paint[c].color * std::max(paint[c].level, 0.0f);
            for (int k = 0; k < 3; ++k) cells[c][k] = std::isfinite(cells[c][k]) ? std::max(cells[c][k], 0.0f) : 0.0f;
            if (const float m = most(cells[c]); m > 1.0f) cells[c] /= m;
        }
        state.hue = most(hue) > 1e-4f ? hue / most(hue) : most(plain.color) > 1e-4f ? plain.color / most(plain.color) : Ogre::Vector3::UNIT_SCALE;
        const auto& place = mSites[i * static_cast<std::size_t>(perLamp)].place;
        if (mComesIn) state.level *= looks.partAt(place);
        if (mGoesOut) state.level = 0.0f;
        if (const float part = arrived(static_cast<int>(i), place); part < 1.0f) {
            const auto& left = mLeavingStates[i];
            const auto* before = &mLeavingCells[i * static_cast<std::size_t>(perLamp)];
            const float turned = mGoesOut ? 0.0f : part;        // celui qui s'éteint garde sa couleur et son faisceau jusqu'au noir
            const auto mixed = [turned](float a, float b) { return a + (b - a) * turned; };
            for (int c = 0; c < perLamp; ++c) cells[c] = before[c] + (cells[c] - before[c]) * turned;
            state.hue = left.hue + (state.hue - left.hue) * turned;
            state.level = left.level + (state.level - left.level) * part;
            state.zoom = mixed(left.zoom, state.zoom);
            state.focus = mixed(left.focus, state.focus);
            state.frost = mixed(left.frost, state.frost);
            if (turned < 0.5f) {
                state.strobe = desk.flashes(left.strobe);
                state.gobo = left.gobo;
                state.goboTurn = left.goboTurn;
                state.prism = left.prism;
                state.prismTurn = left.prismTurn;
            }
        }
        masked = masked || (blinking && state.strobe > 0.0f);
    }
    // Un fondu de look part de ce que le show demande à la lampe, sans le repérage, l'éclat du pupitre ni le noir entre deux éclats.
    mPlainStates.clear();
    if (masked) {
        mPlainStates = mStates;
        mPlainCells = mCells;
    }

    mFlashers.resize(mStates.size(), mFlashers.empty() ? light::Flasher{} : mFlashers.front());
    for (std::size_t i = 0; i < mStates.size(); ++i) {
        auto& state = mStates[i];
        auto* cells = &mCells[i * static_cast<std::size_t>(perLamp)];
        // Repérer un appareil montre tous ceux qui lisent ses canaux : les vrais s'allument ensemble.
        const bool showing = located && (desk.locatedLamp < 0 || desk.locatedLamp / shared == static_cast<int>(i) / shared);
        if (showing) { state.hue = Ogre::Vector3::UNIT_SCALE; state.gobo = state.prism = 0; }
        if (showing || desk.flash) {
            std::fill(cells, cells + perLamp, state.hue);
            state.level = 1.0f;
            state.strobe = mSignal.onlyFlashes() ? mSignal.flashesFor(desk.flashes(2.0f)) : 0.0f;      // la seule lumière qu'elle sache donner
        }
        // Un panneau repéré seul garde pleines sa première rangée et sa première colonne : le coin de sa première LED se voit, donc son sens.
        if (showing && desk.locatedLamp >= 0 && profile.cells.rows > 1 && mSignal.drivesCells())
            for (int c = 0; c < perLamp; ++c) if (c >= profile.cells.columns && c % profile.cells.columns) cells[c] *= 0.1f;
        // Sans canal d'éclats, c'est la lumière qui clignote.
        if (blinking) {
            if (!mFlashers[i].isLit(moment, state.strobe)) state.level = 0.0f;
            state.strobe = 0.0f;
        }
        mSignal.fit(cells);
        if (!mSignal.dims()) {          // allumée ou éteinte, comme la vraie
            for (int c = 0; c < perLamp; ++c) {
                const float m = most(cells[c]);
                cells[c] = m * state.level < light::kLeastLit || (mSignal.onlyFlashes() && state.strobe <= 0.0f) ? Ogre::Vector3::ZERO : cells[c] / m;
            }
            state.level = 1.0f;
        }
    }
    if (afterglow > 0.0f && mSignal.dims()) {
        for (std::size_t i = 0; i < mStates.size(); ++i) {
            for (int c = 0; c < perLamp; ++c) mCells[i * static_cast<std::size_t>(perLamp) + static_cast<std::size_t>(c)] *= mStates[i].level;
            mStates[i].level = 1.0f;
        }
        linger(mHeld, mCells, afterglow, seconds, mFresh);
        // Entre deux couleurs d'une roue, il n'y en a pas d'autre : la lumière traîne, pas la teinte.
        if (mSignal.has(Does::colorWheel)) for (std::size_t i = 0; i < mStates.size(); ++i) mSignal.fit(&mCells[i * static_cast<std::size_t>(perLamp)]);
    } else mHeld.clear();
}

void FixtureNode::give(float weight) {
    auto& universes = light::DmxUniverses::instance();
    const auto perLamp = static_cast<std::size_t>(std::max(mProfile->cells.count(), 1));
    const auto shared = static_cast<std::size_t>(std::max(mMode->shared, 1));
    float light = 0.0f, spoken = 0.0f;
    for (std::size_t i = 0; i < mStates.size(); i += shared) {
        const auto& at = mAddresses[i];
        light += mSignal.encode(mStates[i], &mCells[i * perLamp], mValues);
        spoken += 1.0f;
        for (const auto& v : mValues) {
            if (v.fine < 0) universes.write(getName(), at.universe, at.channel + v.offset, v.value, v.bytes, v.intensity, weight, v.glide, v.base, v.dark, v.step);
            else universes.writeFine(getName(), at.universe, at.channel + v.offset, at.channel + v.fine, v.value, v.intensity, weight, v.base, v.dark, v.step);
        }
    }
    if (spoken > 0.0f) universes.shine(getName(), light / spoken, weight);     // la limite d'éclats compte la lumière, pas les octets
}

void FixtureNode::askNetwork() {
    auto& receiver = light::DmxReceiver::instance();
    auto& universes = light::DmxUniverses::instance();
    struct Page { std::optional<light::Universe> bytes; int artnet = -1, sacn = -1; };      // ce qui arrive, et sous quels numéros on l'attend
    std::map<int, Page> pages;
    const auto routes = universes.routes();
    const auto page = [&](int universe) -> const Page& {
        const auto [at, fresh] = pages.try_emplace(universe);
        auto& one = at->second;
        if (!fresh) return one;
        universes.heed(universe);
        const auto ask = [&](const std::string& protocol, int remote) {
            receiver.listen(protocol, remote);
            if (!one.bytes) one.bytes = receiver.get(protocol, remote);
            if (auto& known = protocol == "sacn" ? one.sacn : one.artnet; known < 0) known = remote;
        };
        // Décochée, une ligne ne dit plus où envoyer, mais toujours par où passe cet univers. Sans ligne : ce que le projet en a
        // noté, puis les numéros d'usage, ceux qu'une ligne neuve propose.
        bool routed = false;
        for (const auto& route : routes) if (route.universe == universe) { ask(route.protocol, route.remote); routed = true; }
        if (routed) return one;
        const auto& notes = LightRig::instance().universes;
        if (const auto note = notes.find(universe); note != notes.end() && note->second.remote >= 0) ask(note->second.protocol, note->second.remote);
        else { ask("artnet", universe - 1); ask("sacn", universe); }
        return one;
    };
    const auto perLamp = static_cast<std::size_t>(std::max(mProfile->cells.count(), 1));
    bool heard = false;
    for (std::size_t i = 0; i < mStates.size(); ++i) {
        auto* cells = &mCells[i * perLamp];
        const auto& at = mAddresses[i];
        const auto& bytes = page(at.universe).bytes;
        if (bytes && at.channel + mMode->footprint() - 1 <= 512) {
            heard = true;
            mSignal.decode(bytes->data() + at.channel - 1, mStates[i], cells);
            mSignal.fit(cells);
        } else {        // personne n'envoie : éteint, à sa place
            const bool fresh = mFresh || static_cast<int>(i) >= mNewFrom;
            const float pan = fresh ? 0.0f : mStates[i].pan, tilt = fresh ? 0.0f : mStates[i].tilt;
            mStates[i] = {};
            mStates[i].pan = pan;
            mStates[i].tilt = tilt;
            mStates[i].level = 0.0f;
            std::fill(cells, cells + perLamp, Ogre::Vector3::ZERO);
        }
    }
    const auto& first = page(mAddresses.front().universe);
    mSpec.getParam("signal")->stringVal = heard ? tr("Received")
        : first.sacn < 0 ? trWith("Nothing received on Art-Net universe {}", first.artnet)
        : first.artnet < 0 ? trWith("Nothing received on sACN universe {}", first.sacn)
        : trWith("Nothing received on Art-Net universe {} or sACN universe {}", first.artnet, first.sacn);
}

FixtureNode::Force FixtureNode::forceFor(float degrees, float share) const {
    // Un faisceau étroit concentre le même flux : des milliers de fois plus fort au centre qu'un large. L'écart est resserré
    // pour que les deux restent lisibles dans la même image ; 1 : une lampe de BBFx à puissance 1. Dans l'air, l'œil juge
    // surtout la densité du trait : un faisceau étroit y garde un avantage.
    const float half = std::clamp(degrees, 0.5f, 170.0f) * 0.5f * Ogre::Math::PI / 180.0f;
    const float candela = std::max(mProfile->beam.lumens * share, 1.0f) / (Ogre::Math::TWO_PI * (1.0f - std::cos(half)));
    return {std::clamp(0.08f * std::pow(candela, 0.35f), 0.1f, 25.0f), std::clamp(0.56f * std::pow(candela / kPlainCandela, 0.3f), 0.3f, 3.4f)};
}

void FixtureNode::light(float seconds) {
    const auto& profile = *mProfile;
    const auto& beam = profile.beam;
    const auto& desk = light::Desk::instance();
    const int columns = std::max(profile.cells.columns, 1), rows = std::max(profile.cells.rows, 1), perLamp = columns * rows;
    const auto* time = RootTimeNode::instance();
    const double moment = time ? time->getTotalTime() : 0.0;
    const bool network = mSpec.getParam("source")->stringVal == "network";

    // Ce que l'œil voit : le pupitre, l'éclat de l'appareil, puis l'inertie du filament.
    auto& shown = mOutput.cells;
    shown.resize(mCells.size());
    double sum = 0.0;
    const bool flashing = mSignal.hasStrobe() || network;       // une console peut faire clignoter par le canal du gradateur
    mFlashers.resize(mStates.size(), mFlashers.empty() ? light::Flasher{} : mFlashers.front());
    if (network) { mGoboSpins.resize(mStates.size()); mPrismSpins.resize(mStates.size()); }
    const auto spun = [moment](Pace& pace, float speed) { return static_cast<float>(std::fmod(pace.at(moment, speed, true), 1.0)) * Ogre::Math::TWO_PI; };
    const float master = mSignal.shownAtDesk(desk.level());         // le pupitre baisse l'ordre envoyé : la lampe en fait ce qu'elle veut
    for (std::size_t i = 0; i < mStates.size(); ++i) {
        const auto& state = mStates[i];
        float level = state.level * master;
        if (flashing && !mFlashers[i].isLit(moment, desk.flashes(std::max(state.strobe, 0.0f)))) level = 0.0f;
        for (int c = 0; c < perLamp; ++c) {
            const auto at = i * static_cast<std::size_t>(perLamp) + static_cast<std::size_t>(c);
            shown[at] = mCells[at] * level;
        }
    }
    if (beam.warmUp > 0.0f) {
        linger(mGlow, shown, beam.warmUp, seconds, mFresh);
        if (mSignal.has(Does::colorWheel)) for (std::size_t i = 0; i < mStates.size(); ++i) mSignal.fit(&shown[i * static_cast<std::size_t>(perLamp)]);
    } else mGlow.clear();
    for (auto& cell : shown) {
        const float m = most(cell);
        sum += m;
        if (m <= 0.0f) { cell = Ogre::Vector3::ZERO; continue; }
        cell = mTints.empty() ? linear(cell) : mTints[static_cast<std::size_t>(std::lround(std::min(m, 1.0f) * static_cast<float>(kTints - 1)))] * light::lightFor(m);
    }
    getOutputs().at("level")->setValue(shown.empty() ? 0.0f : static_cast<float>(sum / static_cast<double>(shown.size())));

    mOutput.beams.clear();
    mOutput.panels.clear();
    mOutput.tubes.clear();
    mOutput.shown = isShown();
    const float wantedAir = std::max(valueOf(*this, "air"), 0.0f), lens = std::max(beam.lens, 0.002f) * kMetre;
    const bool shadow = mSpec.getParam("shadow")->boolVal, tube = profile.kind == "tube";
    // Quelques grosses lampes côte à côte ont chacune leur faisceau ; un panneau et une barre se dessinent d'un bloc.
    const bool single = !tube && (perLamp == 1 || profile.kind == "blinder");
    // L'image d'un panneau additionne déjà ses cellules : sa force est celle d'une dalle entière faite des mêmes LED, quelle que soit sa taille.
    const float face = static_cast<float>(perLamp) * profile.cells.across * (rows > 1 ? profile.cells.down : profile.cells.across);
    const float share = single ? 1.0f / static_cast<float>(perLamp) : face > 0.0f ? kTile / face : 1.0f;
    mAirs.resize(mStates.size());
    float knownZoom = -1.0f, angle = beam.narrow, strength = 1.0f, haze = 1.0f, reach = 300.0f;
    for (std::size_t i = 0; i < mStates.size(); ++i) {
        const auto& state = mStates[i];
        float air = wantedAir;
        if (const float part = arrived(static_cast<int>(i), mSites[i * static_cast<std::size_t>(perLamp)].place); part < 1.0f) air = mLeavingAirs[i] + (air - mLeavingAirs[i]) * (mGoesOut ? 0.0f : part);
        mAirs[i] = air;
        Ogre::Vector3 at, way, up;
        FixtureBodies::aim(profile.body, mPoses[i], at, way, up);
        const auto right = up.crossProduct(way);
        if (state.zoom != knownZoom) {
            knownZoom = state.zoom;
            angle = beam.narrow + (beam.wide - beam.narrow) * state.zoom;
            const auto force = forceFor(angle, share);
            strength = force.surface;
            haze = force.air;
            reach = std::clamp(175.0f * std::pow(strength, 0.55f), 160.0f, 1000.0f);
        }
        const float half = std::clamp(angle, 0.2f, 170.0f) * 0.5f * Ogre::Math::PI / 180.0f;
        const int first = static_cast<int>(i) * perLamp;
        if (tube) {
            const bool lying = columns >= rows;
            const float length = perLamp > 1 ? (lying ? static_cast<float>(columns) * profile.cells.across : static_cast<float>(rows) * profile.cells.down) : profile.size.x;
            const auto along = lying ? right : -up;
            const auto toEnd = along * (length * 0.5f * kMetre);
            mOutput.tubes.push_back({at - toEnd, at + toEnd, beam.wide < 200.0f ? way : Ogre::Vector3::ZERO, lens, first, perLamp, 160.0f, 0.6f * air,
                                     std::clamp(0.02f * std::sqrt(beam.lumens / std::max(length, 0.1f)), 0.2f, 4.0f)});
            continue;
        }
        if (!single) {
            light::PanelSource panel;
            panel.place = at;
            panel.right = right;
            panel.down = -up;
            panel.way = way;
            panel.columns = columns;
            panel.rows = rows;
            panel.first = first;
            panel.across = profile.cells.across * kMetre;
            panel.downStep = (rows > 1 ? profile.cells.down : profile.cells.across) * kMetre;
            panel.half = half;
            panel.lens = lens;
            panel.reach = reach;
            panel.air = kPanelAir * air;
            panel.power = strength;
            panel.shadow = shadow;
            mOutput.panels.push_back(panel);
            continue;
        }
        light::BeamSource source;
        source.way = way;
        source.up = up;
        source.half = half;
        source.softness = std::clamp(beam.softness + state.frost * (1.0f - beam.softness), 0.0f, 1.0f);
        source.half *= 1.0f + 0.35f * state.frost;
        source.lens = lens;
        source.reach = reach;
        source.air = haze * air;
        source.shadow = shadow;
        if (state.gobo > 0 && state.gobo <= static_cast<int>(mGoboLayers.size())) {
            source.gobo = mGoboLayers[static_cast<std::size_t>(state.gobo) - 1];
            source.goboTurn = state.goboAngle * Ogre::Math::PI / 180.0f + (network ? spun(mGoboSpins[i], state.goboTurn) : mGoboTurned);
            source.blur = std::min(std::abs(state.focus - 0.5f) * 2.0f + state.frost, 1.0f);
        }
        source.facets = mSignal.facets(state.prism);
        if (source.facets > 1) {
            source.facetTurn = state.prismAngle * Ogre::Math::PI / 180.0f + (network ? spun(mPrismSpins[i], state.prismTurn) : mPrismTurned);
            source.facetSpread = std::max(half * 1.3f, 0.07f);
        }
        for (int c = 0; c < perLamp; ++c) {
            source.color = shown[static_cast<std::size_t>(first + c)] * strength;
            source.place = at + right * ((static_cast<float>(c % columns) - static_cast<float>(columns - 1) * 0.5f) * profile.cells.across * kMetre)
                         - up * ((static_cast<float>(c / columns) - static_cast<float>(rows - 1) * 0.5f) * profile.cells.down * kMetre);
            if (most(source.color) > 0.0f) mOutput.beams.push_back(source);
        }
    }
}

} // namespace bbfx
