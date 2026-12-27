#pragma once

#include "AnimationNode.h"
#include "AnimationPort.h"
#include "ParamSpec.h"

#include <OgreColourValue.h>
#include <OgreVector.h>

#include <string>
#include <vector>

/// Déclarer les réglages d'un nœud sans répéter chaque nom trois fois.
namespace bbfx {

class NodeSettings {
public:
    NodeSettings(AnimationNode& node, ParamSpec& spec) : mNode(node), mSpec(spec) {}

    /// Un nombre : une entrée et son curseur, du même nom.
    NodeSettings& number(const char* name, const char* label, float value, float low, float high, const char* tip = "") {
        auto def = named(name, label, ParamType::FLOAT, tip);
        def.floatVal = value;
        def.minVal = low;
        def.maxVal = high;
        def.stepVal = (high - low) / 200.0f;
        mSpec.addParam(def);
        return input(name, value, tip);
    }
    /// Une entrée seule.
    NodeSettings& input(const std::string& name, float value, const char* tip = "") {
        mNode.addInput(new AnimationPort(name, value));
        if (*tip) mNode.setPortTooltip(name, tip);
        return *this;
    }
    /// Trois entrées : `nom.x`, `nom.y`, `nom.z`.
    NodeSettings& place(const std::string& name, const Ogre::Vector3& value, const char* tip = "") {
        return input(name + ".x", value.x, tip).input(name + ".y", value.y, tip).input(name + ".z", value.z, tip);
    }
    /// Une entrée reliée à un nœud, sans valeur.
    NodeSettings& link(const char* name, const char* tip) {
        mNode.addInput(new AnimationPort(name, 0.0f, true));
        mNode.setPortTooltip(name, tip);
        return *this;
    }
    NodeSettings& choice(const char* name, const char* label, const std::string& value, std::vector<std::string> choices, const char* tip = "") {
        auto def = named(name, label, ParamType::ENUM, tip);
        def.stringVal = value;
        def.choices = std::move(choices);
        mSpec.addParam(def);
        return *this;
    }
    NodeSettings& toggle(const char* name, const char* label, bool value, const char* tip = "") {
        auto def = named(name, label, ParamType::BOOL, tip);
        def.boolVal = value;
        mSpec.addParam(def);
        return *this;
    }
    NodeSettings& text(const char* name, const char* label, const std::string& value, const char* tip = "", ParamType type = ParamType::STRING) {
        auto def = named(name, label, type, tip);
        def.stringVal = value;
        mSpec.addParam(def);
        return *this;
    }
    NodeSettings& count(const char* name, const char* label, int value, int low, int high, const char* tip = "") {
        auto def = named(name, label, ParamType::INT, tip);
        def.intVal = value;
        def.minVal = static_cast<float>(low);
        def.maxVal = static_cast<float>(high);
        mSpec.addParam(def);
        return *this;
    }
    /// Une couleur : un champ et trois entrées `nom.r`, `nom.g`, `nom.b` (voir ColorSetting).
    NodeSettings& color(const std::string& name, const char* label, const Ogre::ColourValue& value, const char* tip = "") {
        auto def = named(name.c_str(), label, ParamType::COLOR, tip);
        for (int i = 0; i < 3; ++i) def.colorVal[i] = value[i];
        mSpec.addParam(def);
        return input(name + ".r", value.r, tip).input(name + ".g", value.g, tip).input(name + ".b", value.b, tip);
    }

private:
    static ParamDef named(const char* name, const char* label, ParamType type, const char* tip) {
        ParamDef def;
        def.name = name;
        def.label = label;
        def.type = type;
        def.tooltip = tip;
        return def;
    }

    AnimationNode& mNode;
    ParamSpec& mSpec;
};

/// Une couleur se règle par son champ ou par ses trois entrées : ce qui vient de changer entraîne l'autre.
class ColorSetting {
public:
    ColorSetting(AnimationNode& node, ParamSpec& spec, std::string name) : mNode(node), mSpec(spec), mName(std::move(name)) {
        const auto* color = mSpec.getParam(mName);
        for (int i = 0; i < 3; ++i) mSeen[i] = color->colorVal[i];
    }
    Ogre::ColourValue read() {
        static const char* const kParts[3] = {".r", ".g", ".b"};
        auto* color = mSpec.getParam(mName);
        for (int i = 0; i < 3; ++i) {
            auto* port = mNode.getInputs().at(mName + kParts[i]);
            if (color->colorVal[i] != mSeen[i]) port->setValue(color->colorVal[i]);
            mSeen[i] = color->colorVal[i] = port->getValue();
        }
        return Ogre::ColourValue(mSeen[0], mSeen[1], mSeen[2]);
    }

private:
    AnimationNode& mNode;
    ParamSpec& mSpec;
    std::string mName;
    float mSeen[3];
};

inline float valueOf(const AnimationNode& node, const std::string& port) { return node.getInputs().at(port)->getValue(); }
inline Ogre::Vector3 placeAt(const AnimationNode& node, const std::string& name) {
    return {valueOf(node, name + ".x"), valueOf(node, name + ".y"), valueOf(node, name + ".z")};
}

} // namespace bbfx
