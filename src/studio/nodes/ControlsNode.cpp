#include "ControlsNode.h"
#include "../../core/Language.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace bbfx {

static std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n"), last = text.find_last_not_of(" \t\r\n");
    return first == std::string::npos ? std::string() : text.substr(first, last - first + 1);
}

std::vector<ControlsNode::Knob> ControlsNode::read(const std::string& knobs) {
    std::vector<Knob> list;
    std::istringstream all(knobs);
    for (std::string part; std::getline(all, part, ';');) {
        const auto equal = part.find('=');
        const std::string label = trimmed(part.substr(0, equal));
        if (label.empty()) continue;
        std::string id;
        for (const char c : label) id += std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_';
        if (std::any_of(list.begin(), list.end(), [&](const Knob& k) { return k.id == id; }) || id == "enabled" || id == "knobs")
            throw std::runtime_error(trWith("the control \"{}\" cannot be named twice, or like a setting every node has", label));
        list.push_back({id, label, equal == std::string::npos ? 0.5f : std::clamp(std::stof(part.substr(equal + 1)), 0.0f, 1.0f)});
    }
    if (list.size() > kMost) throw std::runtime_error(trWith("at most {} controls", kMost));
    return list;
}

ControlsNode::ControlsNode(const std::string& name, const std::string& knobs) : AnimationNode(name) {
    ParamDef def;
    def.name = "knobs";
    def.label = "Controls";
    def.type = ParamType::STRING;
    def.stringVal = knobs;
    def.tooltip = "The controls and where they start: Energy=0.5; Speed=0.3";
    mSpec.addParam(def);
    setParamSpec(&mSpec);
    rebuildFromParams();
}

void ControlsNode::rebuildFromParams() {
    const std::string wanted = mSpec.getParam("knobs")->stringVal;
    if (wanted == mBuilt && !mKnobs.empty()) return;
    mKnobs = read(wanted);
    mBuilt = wanted;
    // Un bouton retiré de la liste garde son port : les liens et les pistes déjà posés restent valides.
    for (const auto& knob : mKnobs) {
        if (mInputs.contains(knob.id)) continue;
        ParamDef def;
        def.name = knob.id;
        def.label = knob.label;
        def.type = ParamType::FLOAT;
        def.floatVal = knob.value;
        def.stepVal = 0.005f;
        mSpec.addParam(def);
        addInput(new AnimationPort(knob.id, knob.value));
        addOutput(new AnimationPort(knob.id, knob.value));
    }
}

void ControlsNode::update() {
    rebuildFromParams();
    for (const auto& [name, port] : mOutputs)
        if (const auto input = mInputs.find(name); input != mInputs.end()) port->setValue(input->second->getValue());
}

} // namespace bbfx
