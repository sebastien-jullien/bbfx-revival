#include "ControlsNode.h"
#include "../../core/Language.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <utility>

namespace bbfx {

static std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n"), last = text.find_last_not_of(" \t\r\n");
    return first == std::string::npos ? std::string() : text.substr(first, last - first + 1);
}

std::vector<ControlsNode::Knob> ControlsNode::read(const std::string& knobs, std::string& wrong) {
    std::vector<Knob> list;
    const auto tell = [&wrong](std::string text) { if (wrong.empty()) wrong = std::move(text); };
    const auto find = [&list](const std::string& id) { return std::ranges::find(list, id, &Knob::id); };
    std::istringstream all(knobs);
    for (std::string part; std::getline(all, part, ';');) {
        const auto equal = part.find('=');
        const std::string label = trimmed(part.substr(0, equal));
        if (label.empty()) continue;
        std::string id;
        for (const char c : label) id += std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_';
        const auto same = find(id);
        const bool accented = std::ranges::any_of(label, [](char c) { return static_cast<unsigned char>(c) > 127; });
        if (id == "enabled" || id == "knobs" || (same != list.end() && (same->label == label || !accented))) {
            tell(trWith("the control \"{}\" cannot be named twice, or like a setting every node has", label));
            continue;
        }
        if (same != list.end()) {               // deux noms accentués qui se confondent : le second prend un numéro
            int number = 2;
            while (find(id + '_' + std::to_string(number)) != list.end()) ++number;
            id += '_' + std::to_string(number);
        }
        if (list.size() == kMost) {
            tell(trWith("at most {} controls", kMost));
            break;
        }
        float value = 0.5f;
        if (equal != std::string::npos) {
            const std::string text = trimmed(part.substr(equal + 1));
            char* end = nullptr;
            const float given = std::strtof(text.c_str(), &end);
            if (end == text.c_str() || *end || !std::isfinite(given)) tell(trWith("the value of the control \"{}\" is not a number", label));
            else value = std::clamp(given, 0.0f, 1.0f);
        }
        list.push_back({id, label, value});
    }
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

void ControlsNode::add(const Knob& knob) {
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

void ControlsNode::keep(const std::string& id) {
    if (mInputs.contains(id)) return;
    const auto value = mGone.find(id);
    add({id, id, value == mGone.end() ? 0.5f : value->second});
}

void ControlsNode::rebuildFromParams() {
    const std::string wanted = mSpec.getParam("knobs")->stringVal;
    if (wanted == mBuilt && !mKnobs.empty()) return;
    mWrong.clear();
    const auto before = std::exchange(mKnobs, read(wanted, mWrong));
    mBuilt = wanted;
    // Un bouton retiré de la liste garde son port : les liens et les pistes déjà posés restent valides.
    for (const auto& knob : mKnobs) {
        const auto input = mInputs.find(knob.id);
        if (input == mInputs.end()) {
            add(knob);
            continue;
        }
        // Départ réécrit : le bouton le suit s'il n'a pas bougé.
        const auto was = std::ranges::find(before, knob.id, &Knob::id);
        if (was == before.end() || was->value == knob.value || input->second->getValue() != was->value) continue;
        mSpec.getParam(knob.id)->floatVal = knob.value;
        input->second->setValue(knob.value);
    }
}

void ControlsNode::update() {
    rebuildFromParams();
    for (const auto& [name, port] : mOutputs)
        if (const auto input = mInputs.find(name); input != mInputs.end()) port->setValue(input->second->getValue());
    setErrorText(mWrong);
}

} // namespace bbfx
