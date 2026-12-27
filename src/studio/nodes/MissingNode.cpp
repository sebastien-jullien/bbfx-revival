#include "MissingNode.h"

namespace bbfx {

MissingNode::MissingNode(const std::string& name, nlohmann::json saved, const std::string& reason)
    : AnimationNode(name), mSaved(std::move(saved)) {
    const auto names = [this](const char* key) {
        std::vector<std::string> out;
        if (const auto it = mSaved.find(key); it != mSaved.end() && it->is_array())
            for (const auto& n : *it) if (n.is_string()) out.push_back(n.get<std::string>());
        return out;
    };
    for (const auto& port : names("inputNames")) {
        if (mInputs.count(port)) continue;
        // Les entrées qui portent un lien plutôt qu'une valeur en acceptent plusieurs.
        const bool link = port == "entity" || port == "audio" || port.ends_with("_source");
        addInput(new AnimationPort(port, 0.0f, link));
    }
    for (const auto& port : names("outputNames"))
        if (!mOutputs.count(port)) addOutput(new AnimationPort(port, 0.0f));
    if (const auto ports = mSaved.find("ports"); ports != mSaved.end() && ports->is_object())
        for (const auto& [port, value] : ports->items())
            if (const auto it = mInputs.find(port); it != mInputs.end() && value.is_number())
                it->second->setValue(value.get<float>());
    setErrorText(getWantedType() + ": " + reason);
}

nlohmann::json MissingNode::savedState() const {
    nlohmann::json n = mSaved;
    n["id"] = getName();
    return n;
}

} // namespace bbfx
