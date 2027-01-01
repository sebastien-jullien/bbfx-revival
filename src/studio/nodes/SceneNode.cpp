#include "SceneNode.h"
#include "../../fx/Picture.h"
#include "../../core/Animator.h"
#include "../../core/Preload.h"
#include "../../core/Score.h"

namespace bbfx {

SceneNode::SceneNode(const std::string& name) : AnimationNode(name), mScenery(Stages::instance().get(name)) {
    const auto input = [this](const char* id, bool reference, const char* tip) {
        addInput(new AnimationPort(id, 0.0f, reference));
        setPortTooltip(id, tip);
    };
    input("activate", false, "Going to 1 puts this scene on screen.");
    input("mask_source", true, "Optional: a node that makes a texture or plays a video. Its brightness drives the 'mask' transition.");
    const auto output = [this](const char* id, const char* tip) {
        addOutput(new AnimationPort(id));
        setPortTooltip(id, tip);
    };
    output("active", "1 while the scene is on screen.");
    output("entered", "1 for one frame when the scene enters.");
    output("beat", "Beats since the scene entered.");
    output("presence", "Share of the picture taken by the scene, 0 to 1. Moves during a transition.");

    ParamDef transition;
    transition.name = "transition"; transition.label = "Transition"; transition.type = ParamType::ENUM;
    transition.choices = transitionNames(); transition.stringVal = "cut";
    transition.tooltip = "How the scene enters when it is called by hand, by a pad or by a link. A section of the score uses its own.";
    mSpec.addParam(transition);
    ParamDef beats;
    beats.name = "beats"; beats.label = "Transition length (beats)"; beats.type = ParamType::FLOAT;
    beats.floatVal = 2.0f; beats.minVal = 0.0f; beats.maxVal = 32.0f; beats.stepVal = 0.25f;
    mSpec.addParam(beats);
    ParamDef mask;
    mask.name = "mask"; mask.label = "Mask"; mask.type = ParamType::TEXTURE;
    mask.tooltip = "Picture of the 'mask' transition: dark areas change first. Empty: ink spreading from the centre.";
    mSpec.addParam(mask);
    ParamDef background;
    background.name = "background"; background.label = "Background"; background.type = ParamType::COLOR;
    background.colorVal[0] = background.colorVal[1] = background.colorVal[2] = 0.0f;
    mSpec.addParam(background);
    ParamDef view;      // place de la caméra de travail, tenue par la vue 3D
    view.name = "view"; view.type = ParamType::STRING; view.hidden = true;
    mSpec.addParam(view);
    setParamSpec(&mSpec);
}

bool SceneNode::isShown() const { return Stages::instance().getMix().to == mScenery; }

StageTransition SceneNode::getTransition() const {
    StageTransition t{mSpec.getParam("transition")->stringVal, mSpec.getParam("beats")->floatVal, mSpec.getParam("mask")->stringVal};
    if (t.kind == "cut") t.beats = 0.0;
    for (const auto* output : Animator::instance()->getSourcePorts(mInputs.at("mask_source")))
        if (const auto made = offeredBy(*output, {"texture_out", "current_texture", "texture"}); !made.empty()) { t.mask = made; return t; }
    return t;
}

void SceneNode::show(int grid) const {
    if (mEnabled) Stages::instance().ask(mName, getTransition(), grid);
}

void SceneNode::update() {
    const auto* colour = mSpec.getParam("background")->colorVal;
    mScenery->background = Ogre::ColourValue(colour[0], colour[1], colour[2]);

    const bool called = mInputs.at("activate")->getValue() >= 0.5f;
    if (called && !mCalled) show();
    mCalled = called;

    const auto& mix = Stages::instance().getMix();
    const bool shown = isShown();
    const float part = mix.part();
    mOutputs.at("active")->setValue(shown ? 1.0f : 0.0f);
    mOutputs.at("entered")->setValue(shown && !mShown ? 1.0f : 0.0f);
    mOutputs.at("beat")->setValue(shown ? static_cast<float>(mix.elapsed) : 0.0f);
    mOutputs.at("presence")->setValue(shown ? part : mix.from == mScenery ? 1.0f - part : 0.0f);
    mShown = shown;

    // Le masque du passage est prêt avant lui.
    const auto& mask = mSpec.getParam("mask")->stringVal;
    Preload::instance().readyPicture(mask.empty() ? "transition_mask.png" : mask);
}

void SceneNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (en) return;
    Stages::instance().leave(mScenery.get());
    mShown = mCalled = false;
    for (auto& [name, port] : mOutputs) port->setValue(0.0f);
}

void SceneNode::cleanup() { Stages::instance().leave(mScenery.get()); }

SceneNode* SceneNode::find(const std::string& name) {
    auto* animator = Animator::instance();
    return animator ? dynamic_cast<SceneNode*>(animator->getRegisteredNode(name)) : nullptr;
}

std::string SceneNode::shownName() {
    const auto& to = Stages::instance().getMix().to;
    return to ? to->getName() : std::string();
}

void SceneNode::showAgain(const std::string& name) {
    if (!name.empty() && shownName().empty() && find(name)) Stages::instance().show(name);
}

std::vector<std::string> SceneNode::members(const std::string& scene) {
    std::vector<std::string> names;
    auto* animator = Animator::instance();
    if (!animator || scene.empty()) return names;
    for (const auto& name : animator->getRegisteredNodeNames())
        if (const auto* node = animator->getRegisteredNode(name); node->getStage() && node->getStage()->getName() == scene)
            names.push_back(name);
    return names;
}

} // namespace bbfx
