#include "ShotNode.h"
#include "Placed.h"

#include <OgreCamera.h>
#include <OgreEntity.h>
#include <OgreRay.h>
#include <OgreSceneNode.h>
#include <OgreSimpleSpline.h>
#include <OgreViewport.h>

#include <algorithm>
#include <cmath>
#include <sstream>

namespace bbfx {

static constexpr float kNear = 6.0f;        // la caméra ne s'approche pas plus d'un objet

/// Bruit doux de -1 à 1 : une main qui tient la caméra. Le même temps rend toujours le même geste.
static float sway(double time, int channel) {
    const auto at = [channel](long long i) {
        auto n = static_cast<unsigned long long>(i) * 0x9E3779B97F4A7C15ull + static_cast<unsigned long long>(channel) * 0xBF58476D1CE4E5B9ull;
        n ^= n >> 31; n *= 0x94D049BB133111EBull; n ^= n >> 29;
        return static_cast<float>(n & 0xFFFFFF) / 8388607.5f - 1.0f;
    };
    const double whole = std::floor(time);
    const auto i = static_cast<long long>(whole);
    float t = static_cast<float>(time - whole);
    t = t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
    return at(i) + (at(i + 1) - at(i)) * t;
}

static float hand(double time, int channel) { return 0.65f * sway(time, channel) + 0.35f * sway(time * 2.7, channel + 7); }

ShotNode::ShotNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("kind", "Shot", "orbit", {"fixed", "orbit", "travel", "crane", "shoulder", "top", "path"},
                "fixed: stays put. orbit: turns around the target. travel: from one place to another. crane: rises or sinks "
                "around the target. shoulder: held by hand. top: from above. path: through the points taken.")
        .number("lens", "Lens", 45.0f, 10.0f, 100.0f, "Vertical angle in degrees: small brings closer, wide shows more.")
        .number("lens_end", "Lens at end", 0.0f, 0.0f, 100.0f, "Angle at the end of the move. 0: does not change.")
        .number("beats", "Length (beats)", 16.0f, 0.25f, 128.0f, "Beats the move takes.")
        .choice("ease", "Pace", "smooth", {"even", "smooth", "start slow", "end slow"})
        .choice("after", "At the end", "stay", {"stay", "again", "back and forth", "go on"},
                "What happens once the move is over. An orbit usually goes on.")
        .number("blend", "Glide (beats)", 0.0f, 0.0f, 32.0f, "Beats to glide from the previous shot. 0: straight cut.")
        // Autour de la cible
        .number("radius", "Distance", 150.0f, 5.0f, 1000.0f, "Distance to the target.")
        .number("angle", "Angle", 0.0f, -360.0f, 360.0f, "Where the shot starts around the target.")
        .number("turn", "Turn", 90.0f, -720.0f, 720.0f, "Degrees turned over the length of the move.")
        .number("height", "Height", 25.0f, -500.0f, 500.0f, "Height above the target.")
        .number("height_end", "Height at end", 25.0f, -500.0f, 500.0f, "Height at the end of the move (orbit and crane).")
        // D'un point à un autre
        .place("from", {-80.0f, 25.0f, 140.0f}, "Place at the start (fixed, travel, shoulder).")
        .place("to", {80.0f, 25.0f, 140.0f}, "Place at the end (travel, shoulder).")
        .place("look", Ogre::Vector3::ZERO, "Point looked at, or shift from the linked target.")
        .number("roll", "Tilt", 0.0f, -180.0f, 180.0f, "Degrees the horizon leans.")
        .number("wobble", "Hand", 0.0f, 0.0f, 1.0f, "How much the camera moves as if held by hand.")
        .toggle("avoid", "Stay out of objects", true, "Steps forward when an object would swallow the camera.")
        // Coups
        .number("punch", "Punch", 0.0f, 0.0f, 1.0f, "Zoom hit: link a kick. It comes back by itself.")
        .number("punch_size", "Punch size", 0.18f, 0.0f, 0.8f, "Share of the lens a full hit takes away.")
        .number("punch_fall", "Punch return (s)", 0.25f, 0.02f, 3.0f)
        .number("shake", "Shake", 0.0f, 0.0f, 1.0f, "Shake hit: link a kick or a level.")
        .number("shake_size", "Shake size", 1.5f, 0.0f, 10.0f, "Degrees at a full hit.")
        .number("shake_speed", "Shake speed", 14.0f, 1.0f, 40.0f)
        .number("shake_fall", "Shake return (s)", 0.35f, 0.02f, 3.0f)
        // Image
        .number("aperture", "Blur of the distance", 0.0f, 0.0f, 1.0f, "0: everything is sharp. The target stays sharp.")
        .number("focus", "Focus shift", 0.0f, -300.0f, 300.0f, "Moves the sharp point in front of or behind the target.")
        .number("shutter", "Motion blur", 0.0f, 0.0f, 1.0f)
        .input("activate", 0.0f, "Goes above 0.5: this shot goes on air.")
        .link("target", "Object to look at.")
        .text("points", "Points", "");
    mSpec.getParam("points")->hidden = true;
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("live", 0.0f));
    addOutput(new AnimationPort("position.x", 0.0f));
    addOutput(new AnimationPort("position.y", 0.0f));
    addOutput(new AnimationPort("position.z", 0.0f));
}

ShotNode::~ShotNode() { cleanup(); }
void ShotNode::cleanup() { ShowCamera::instance().forget(*this); }

double ShotNode::getBlend() const { return std::max(0.0f, in("blend")); }

void ShotNode::update() {
    const bool asked = in("activate") > 0.5f;
    if (asked && !mAsked) cue(0.0);
    mAsked = asked;

    const float dt = RootTimeNode::instance()->getOutputs().at("dt")->getValue();
    // Un coup monte aussitôt et retombe seul ; un niveau tenu est suivi.
    const auto hit = [dt](float& left, float& was, float value, float fall) {
        left *= std::exp(-dt * 3.0f / std::max(fall, 0.02f));
        if (value > was) left = std::max(left, std::min(value, 1.0f));
        was = value;
    };
    hit(mPunch, mPunchWas, in("punch"), in("punch_fall"));
    hit(mShake, mShakeWas, in("shake"), in("shake_fall"));
    mShakeTime += dt * in("shake_speed");

    const bool live = ShowCamera::instance().getShot(mScene) == this;
    getOutputs().at("live")->setValue(live ? 1.0f : 0.0f);
    if (live) {
        const auto place = mScene->getCamera("MainCamera")->getDerivedPosition();
        for (int i = 0; i < 3; ++i) getOutputs().at(std::string("position.") + "xyz"[i])->setValue(place[i]);
    }
}

Ogre::Vector3 ShotNode::target() const { return linkedPlace(*this, "target").value_or(Ogre::Vector3::ZERO) + placeAt(*this, "look"); }

float ShotNode::part(double beat) const {
    double t = beat / std::max(0.25f, in("beats"));
    const auto& after = mSpec.getParam("after")->stringVal;
    if (after == "go on") return static_cast<float>(t);                 // sans accélération : il ne finit pas
    if (after == "again") t -= std::floor(t);
    else if (after == "back and forth") t = 1.0 - std::abs(1.0 - std::fmod(t, 2.0));
    const float x = static_cast<float>(std::clamp(t, 0.0, 1.0));
    const auto& ease = mSpec.getParam("ease")->stringVal;
    if (ease == "smooth") return x * x * (3.0f - 2.0f * x);
    if (ease == "start slow") return x * x;
    if (ease == "end slow") return 1.0f - (1.0f - x) * (1.0f - x);
    return x;
}

std::vector<Ogre::Vector3> ShotNode::getPoints() const {
    std::vector<Ogre::Vector3> points;
    std::istringstream text(mSpec.getParam("points")->stringVal);
    for (Ogre::Vector3 p; text >> p.x >> p.y >> p.z;) points.push_back(p);
    return points;
}

void ShotNode::clearPoints() { mSpec.getParam("points")->stringVal.clear(); }

Ogre::Vector3 ShotNode::placeAtBeat(double beat, const Ogre::Vector3& target) const {
    const auto& kind = mSpec.getParam("kind")->stringVal;
    const float t = part(beat);
    const float radius = in("radius");
    if (kind == "orbit" || kind == "crane") {
        const float height = in("height") + (in("height_end") - in("height")) * std::clamp(t, 0.0f, 1.0f);
        const float angle = Ogre::Math::DegreesToRadians(in("angle") + in("turn") * t);
        // La distance reste la même quand la hauteur change : la caméra suit une sphère.
        const float across = std::sqrt(std::max(radius * radius - height * height, radius * radius * 0.01f));
        return target + Ogre::Vector3(std::sin(angle) * across, height, std::cos(angle) * across);
    }
    if (kind == "top") return target + Ogre::Vector3(0.0f, radius, 0.0f);
    if (kind == "travel" || kind == "shoulder") return Ogre::Math::lerp(placeAt(*this, "from"), placeAt(*this, "to"), t);
    if (kind == "path") {
        const auto points = getPoints();
        if (points.size() > 1) {
            Ogre::SimpleSpline curve;
            for (const auto& p : points) curve.addPoint(p);
            return curve.interpolate(std::clamp(t, 0.0f, 1.0f));
        }
        if (!points.empty()) return points.front();
    }
    return placeAt(*this, "from");
}

Ogre::Vector3 ShotNode::keepOut(const Ogre::Vector3& place, const Ogre::Vector3& target) const {
    const auto ahead = target - place;
    const float distance = ahead.length();
    if (distance < 1e-3f) return place;
    const Ogre::Ray ray(place, ahead / distance);
    float step = 0.0f;
    // Sortir d'un objet peut faire entrer dans son voisin.
    for (int pass = 0; pass < 3; ++pass) {
        const auto here = ray.getPoint(step);
        bool inside = false;
        for (const auto& [name, object] : mScene->getMovableObjects(Ogre::MOT_ENTITY)) {
            if (!object->isVisible() || !object->isInScene() || !(object->getVisibilityFlags() & 1u)) continue;
            auto box = object->getWorldBoundingBox(true);
            if (!box.isFinite() || box.contains(target)) continue;
            box.setMinimum(box.getMinimum() - kNear * 0.5f);
            box.setMaximum(box.getMaximum() + kNear * 0.5f);
            if (!box.contains(here)) continue;
            // Sortie de la boîte, du côté de la cible.
            float exit = distance;
            for (int axis = 0; axis < 3; ++axis) {
                const float d = ray.getDirection()[axis];
                if (std::abs(d) < 1e-6f) continue;
                exit = std::min(exit, ((d > 0.0f ? box.getMaximum() : box.getMinimum())[axis] - place[axis]) / d);
            }
            if (exit > step) { step = exit + 0.01f; inside = true; }
        }
        if (!inside) break;
    }
    return ray.getPoint(std::min(step, distance - std::min(kNear, distance * 0.5f)));
}

CameraPose ShotNode::poseAt(double beat, double seconds) const {
    CameraPose pose;
    const auto& kind = mSpec.getParam("kind")->stringVal;
    const auto look = target();
    pose.position = placeAtBeat(beat, look);

    const float hold = std::max(in("wobble"), kind == "shoulder" ? 0.35f : 0.0f);
    const float distance = std::max((look - pose.position).length(), 1.0f);
    if (hold > 0.0f)
        for (int axis = 0; axis < 3; ++axis) pose.position[axis] += hand(seconds * 0.45, axis) * hold * distance * 0.03f;
    if (mSpec.getParam("avoid")->boolVal) pose.position = keepOut(pose.position, look);

    // Focale : l'aller, puis le coup de zoom.
    const float end = in("lens_end");
    const float lens = end > 0.0f ? in("lens") + (end - in("lens")) * std::clamp(part(beat), 0.0f, 1.0f) : in("lens");
    pose.lens = std::clamp(lens * (1.0f - in("punch_size") * mPunch), 5.0f, 130.0f);

    // Direction : la cible, puis la main et les secousses, assez petites pour qu'elle reste dans l'image.
    const auto ahead = (look - pose.position).normalisedCopy();
    const float steep = std::abs(ahead.y);
    const float lean = in("roll") + (kind == "top" ? in("angle") + in("turn") * part(beat) : 0.0f);
    auto side = ahead.crossProduct(Ogre::Vector3::UNIT_Y).normalisedCopy();
    if (steep > 0.98f) {        // près de la verticale, l'horizon ne dit plus rien : le côté vient peu à peu de l'angle du plan
        const float turned = Ogre::Math::DegreesToRadians(in("angle") + in("turn") * part(beat));
        side = kind != "orbit" && kind != "crane" ? Ogre::Vector3::UNIT_X
             : Ogre::Math::lerp(side, Ogre::Vector3(std::cos(turned), 0.0f, -std::sin(turned)), std::min((steep - 0.98f) * 50.0f, 1.0f)).normalisedCopy();
    }
    const auto up = side.crossProduct(ahead).normalisedCopy();
    pose.turn = Ogre::Quaternion(ahead.crossProduct(up).normalisedCopy(), up, -ahead);
    const float limit = pose.lens * 0.2f;
    const auto off = [&](int channel) {
        const float shake = hand(mShakeTime, 20 + channel) * in("shake_size") * mShake;
        return Ogre::Degree(std::clamp(hand(seconds * 0.7, 10 + channel) * hold * 2.0f + shake, -limit, limit));
    };
    pose.turn = pose.turn * Ogre::Quaternion(off(0), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(off(1), Ogre::Vector3::UNIT_X)
              * Ogre::Quaternion(off(2) + Ogre::Degree(lean), Ogre::Vector3::UNIT_Z);

    pose.focus = std::max((look - pose.position).length() + in("focus"), 1.0f);
    pose.aperture = in("aperture");
    pose.shutter = in("shutter");
    return pose;
}

void ShotNode::setPlace(const std::string& name, const Ogre::Vector3& place) {
    for (int i = 0; i < 3; ++i) set(name + "." + "xyz"[i], place[i]);
}

void ShotNode::takeView(const Ogre::Vector3& position, const Ogre::Vector3& direction, float lens, Take take) {
    const auto& kind = mSpec.getParam("kind")->stringVal;
    if (take == Take::Point) {
        std::ostringstream text;
        for (const auto& p : getPoints()) text << p.x << ' ' << p.y << ' ' << p.z << ' ';
        text << position.x << ' ' << position.y << ' ' << position.z;
        mSpec.getParam("points")->stringVal = text.str();
        return;
    }
    const bool start = take == Take::Start;
    set(start ? "lens" : "lens_end", lens);
    const auto linked = linkedPlace(*this, "target");
    // Sans objet relié, la cible est ce que la vue avait devant elle.
    if (start && !linked) {
        const float ahead = kind == "orbit" || kind == "crane" || kind == "top" ? in("radius") : 100.0f;
        setPlace("look", position + direction.normalisedCopy() * ahead);
    }
    if (kind == "orbit" || kind == "crane") {
        const auto off = position - target();
        const float angle = Ogre::Math::ATan2(off.x, off.z).valueDegrees();
        if (start) {
            set("radius", off.length());
            set("angle", angle);
            set("height", off.y);
            set("height_end", off.y);
        } else {
            set("turn", std::remainder(angle - in("angle"), 360.0f));
            set("height_end", off.y);
        }
    } else if (kind == "top") {
        set("radius", std::max(position.y - target().y, kNear));
    } else {
        setPlace(start ? "from" : "to", position);
    }
}

} // namespace bbfx
