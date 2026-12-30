#include "FacesNode.h"
#include "Placed.h"
#include "SceneObjectNode.h"
#include "../render/LaidPicture.h"
#include "../../audio/Sound.h"
#include "../../core/Animator.h"
#include "../../core/NodeSettings.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/Picture.h"

#include <OgreEntity.h>
#include <OgreMesh.h>
#include <OgreSubEntity.h>
#include <OgreSubMesh.h>
#include <OgreTextureManager.h>

#include <algorithm>
#include <cmath>

namespace bbfx {

namespace {
constexpr const char* kPorts[FacesNode::kPictures] = {"face_1", "face_2", "face_3", "face_4", "face_5", "face_6", "face_7", "face_8"};
constexpr const char* kNotAFace = "rest";
}

FacesNode::FacesNode(const std::string& name) : AnimationNode(name) {
    NodeSettings settings(*this, mSpec);
    settings.link("entity", "Link a 3D object: each of its parts is a face")
        .choice("spread", "Pictures", "one per face", {"one per face", "whole object"},
                "One per face: the first picture on the first face, the second on the next... Whole object: a single one thrown over everything");
    for (const char* port : kPorts) settings.link(port, "Link a video, a texture or a drawing. With fewer pictures than faces, they come round again");
    settings.count("faces", "Faces", 0, 0, 64, "0: every part of the model, except the one called rest. Otherwise only the first ones; the others keep their material")
        .number("shift", "Shift", 0.0f, -64.0f, 64.0f, "Every whole step moves the pictures one face further")
        .number("beats", "Move every", 0.0f, 0.0f, 32.0f, "In beats: the pictures move one face further. 0: they stay")
        .choice("laid", "Laid", "automatic", {"automatic", "as the model says", "flat"},
                "Flat: straight on each face, seen from the front. Automatic: as the model says when it lays a whole picture on the face, otherwise flat")
        .choice("fit", "Fit", "fill", {"fill", "stretch"}, "Fill: the picture keeps its proportions, what sticks out is cut. Stretch: all of it, pulled to the shape of the face")
        .number("depth", "Room depth", 0.0f, 0.0f, 4.0f, "0: the picture is on the face. Above: a room seems to open behind each face, this many times its height; the picture is on its far wall and spreads to the sides")
        .number("edges", "Edge light", 0.0f, 0.0f, 10.0f, "Lines of light around each face, and along the corners of its room")
        .color("edge", "Edge Color", Ogre::ColourValue::White, "Color of those lines")
        .number("screen", "Screen light", 1.2f, 0.0f, 10.0f, "0: the picture is painted on. Above: it shines like a screen")
        .number("sound", "Follow the sound", 0.0f, 0.0f, 2.0f, "Each face shines with its own part of the sound, the first one with the bass")
        .link("projector", "Whole object: link an object or a light, the picture is thrown from there")
        .number("picture_size", "Picture size", 0.0f, 0.0f, 500.0f, "Whole object. 0: the size of the object");

    ParamDef target;
    target.name = "target_entity";
    target.label = "Target Entity";
    target.type = ParamType::STRING;
    target.readOnly = true;
    target.tooltip = "Objects linked to the entity input. If several nodes dress the same object, the last one linked shows.";
    mSpec.addParam(target);
    setParamSpec(&mSpec);
    mEdge = std::make_unique<ColorSetting>(*this, mSpec, "edge");
}

FacesNode* FacesNode::wornBy(const AnimationNode& object) {
    FacesNode* last = nullptr;
    unsigned rank = 0;
    if (const auto* animator = Animator::instance())
        for (auto* one : animator->nodesOf<FacesNode>()) {
            const auto worn = one->mWorn.find(object.getName());
            if (worn == one->mWorn.end() || !one->isEnabled() || one->mPictures.empty() || worn->second.rank <= rank) continue;
            last = one;
            rank = worn->second.rank;
        }
    return last;
}

void FacesNode::followLinks() {
    auto* animator = Animator::instance();
    if (!animator) return;
    std::vector<std::string> now;
    for (const auto* source : animator->getSourceNodes(getInputs().at("entity"))) now.push_back(source->getName());
    std::erase_if(mWorn, [&](const auto& one) { return std::find(now.begin(), now.end(), one.first) == now.end(); });
    for (const auto& name : now)
        if (!mWorn.count(name)) mWorn[name].rank = nextCascadeApplySeq();
    showTargets(now);
}

void FacesNode::update() {
    followLinks();
    std::vector<Shown> now;
    for (const char* port : kPorts)
        if (auto picture = linkedPicture(*this, port); !picture.empty()) now.push_back({std::move(picture), linkedSeeThrough(*this, port)});
    mPictures = std::move(now);
}

void FacesNode::study(const SceneObjectNode& object, Worn& worn) const {
    const auto& mesh = *object.getEntity()->getMesh();
    worn.version = object.getEntityVersion();
    worn.spans = pictureSpans(mesh);
    worn.matters.clear();
    worn.matters.resize(mesh.getNumSubMeshes());
}

void FacesNode::paint(SceneObjectNode& object, const std::string& under) {
    auto* entity = object.getEntity();
    const auto found = mWorn.find(object.getName());
    if (!entity || found == mWorn.end() || mPictures.empty()) return;
    auto& worn = found->second;
    if (worn.version != object.getEntityVersion()) study(object, worn);

    const auto& names = entity->getMesh()->getSubMeshNameMap();
    const auto rest = names.find(kNotAFace);
    const int parts = static_cast<int>(entity->getNumSubEntities()), asked = mSpec.getParam("faces")->intVal, count = static_cast<int>(mPictures.size());
    const bool whole = mSpec.getParam("spread")->stringVal == "whole object", fill = mSpec.getParam("fit")->stringVal == "fill";
    const auto& laid = mSpec.getParam("laid")->stringVal;
    const float screen = std::max(valueOf(*this, "screen"), 0.0f), sound = std::max(valueOf(*this, "sound"), 0.0f), every = valueOf(*this, "beats");
    double moved = std::floor(valueOf(*this, "shift"));
    if (const auto* time = RootTimeNode::instance(); time && every > 0.0f) moved += std::floor(time->getExactBeat() / every + 1e-4);
    const int shift = std::isfinite(moved) ? static_cast<int>(std::fmod(moved, static_cast<double>(count))) + count : 0;
    const auto scale = object.getSceneNode()->_getDerivedScale();
    const float depth = whole ? 0.0f : std::max(valueOf(*this, "depth"), 0.0f), edges = whole ? 0.0f : std::max(valueOf(*this, "edges"), 0.0f);
    const auto edge = mEdge->read();
    const auto& bands = Sound::instance().getBands();

    int faces = 0;
    for (int part = 0; part < parts; ++part)
        if (rest == names.end() || rest->second != part) ++faces;
    if (asked > 0) faces = std::min(faces, asked);

    for (int part = 0, face = 0; part < parts; ++part) {
        auto* dressed = entity->getSubEntity(static_cast<std::size_t>(part));
        auto& matter = worn.matters[static_cast<std::size_t>(part)];
        if ((rest != names.end() && rest->second == part) || face >= faces) {
            if (matter && dressed->getMaterial() == matter->get())      // elle n'est plus une face : sa matière revient
                under.empty() ? dressed->setMaterial(dressed->getSubMesh()->getMaterial()) : dressed->setMaterialName(under);
            matter.reset();
            continue;
        }
        const auto& shown = mPictures[static_cast<std::size_t>(((whole ? 0 : face) + shift) % count)];
        if (!matter) matter = std::make_unique<OwnMatter>("BBFx/PlainMatter");
        const auto& own = dressed->getSubMesh()->getMaterial();
        matter->wear(under.empty() && own ? own->getName() : under, shown.picture, screen > 0.0f ? 1.0f : 0.0f, shown.seeThrough);
        const float heard = bands[static_cast<std::size_t>(faces > 1 ? face * (Sound::kBands - 1) / (faces - 1) : 4)];
        const float light = std::max(1.0f - std::min(sound, 1.0f) + sound * heard * 1.6f, 0.0f);
        matter::set(*matter->get(), screen > 0.0f ? "glow" : "color", screen > 0.0f ? Ogre::Vector4(1.0f, 1.0f, 1.0f, screen * light) : Ogre::Vector4(light, light, light, 1.0f));
        matter->pass()->getFragmentProgramParameters()->setNamedConstant("laidEdge", Ogre::Vector4(edge.r, edge.g, edge.b, edges * light));
        if (whole) {
            LaidPicture{"projected", shown.picture, entity->getWorldBoundingBox(true), linkedPlace(*this, "projector"), valueOf(*this, "picture_size")}.on(*matter);
        } else {
            const auto& span = worn.spans[static_cast<std::size_t>(part)];
            const bool flat = depth > 0.0f || laid == "flat" || (laid == "automatic" && !span.covers);
            matter::set(*matter->get(), "laid", {flat ? 1.0f : 0.0f, std::max(span.flatShape(scale), 0.01f), depth, 0.0f});
            matter->pass()->getFragmentProgramParameters()->setNamedConstant("laidFrom", span.flat * object.getSceneNode()->_getFullTransform().inverse());
            const auto texture = Ogre::TextureManager::getSingleton().getByName(shown.picture, Ogre::RGN_AUTODETECT);
            const float wide = texture && texture->getHeight() ? static_cast<float>(texture->getWidth()) / static_cast<float>(texture->getHeight()) : 1.0f;
            const float shape = flat ? span.flatShape(scale) : span.shape(scale);
            const float across = fill && shape > 0.0f ? std::min(shape / wide, 1.0f) : 1.0f, down = fill && shape > 0.0f ? std::min(wide / shape, 1.0f) : 1.0f;
            matter::set(*matter->get(), "tiles", {across, down, (1.0f - across) * 0.5f, (1.0f - down) * 0.5f});
        }
        if (dressed->getMaterial() != matter->get()) dressed->setMaterial(matter->get());
        ++face;
    }
}

void FacesNode::onLinkChanged() { followLinks(); }

void FacesNode::cleanup() {
    mPictures.clear();
    // L'objet reprend sa matière avant que celles-ci disparaissent.
    if (auto* animator = Animator::instance())
        for (const auto& [name, worn] : mWorn)
            if (auto* object = dynamic_cast<SceneObjectNode*>(animator->getRegisteredNode(name))) object->dress();
    mWorn.clear();
}

} // namespace bbfx
