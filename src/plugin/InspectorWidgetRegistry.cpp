#include "plugin/InspectorWidgetRegistry.h"

#include "core/ParamSpec.h"

namespace bbfx {

InspectorWidgetRegistry& InspectorWidgetRegistry::instance() {
    static InspectorWidgetRegistry inst;
    return inst;
}

void InspectorWidgetRegistry::put(Entries& entries, const std::string& pluginId, Callback cb) {
    std::erase_if(entries, [&](const Entry& e) { return e.pluginId == pluginId; });
    entries.push_back({pluginId, std::move(cb)});
}

void InspectorWidgetRegistry::registerForPort(const std::string& pluginId,
                                               const std::string& nodeType,
                                               const std::string& portName,
                                               Callback cb) {
    put(mExact[nodeType + "." + portName], pluginId, std::move(cb));
}

void InspectorWidgetRegistry::registerForPortWildcard(const std::string& pluginId,
                                                      const std::string& portName,
                                                      Callback cb) {
    put(mWildcard[portName], pluginId, std::move(cb));
}

void InspectorWidgetRegistry::unregisterByPlugin(const std::string& pluginId) {
    for (auto* table : {&mExact, &mWildcard}) {
        for (auto& [key, entries] : *table) std::erase_if(entries, [&](const Entry& e) { return e.pluginId == pluginId; });
        std::erase_if(*table, [](const auto& kept) { return kept.second.empty(); });
    }
}

bool InspectorWidgetRegistry::tryDraw(const std::string& nodeType,
                                      const std::string& nodeName,
                                      const std::string& portName,
                                      ParamDef& param) {
    auto exactKey = nodeType + "." + portName;
    auto itExact = mExact.find(exactKey);
    // Une copie : le widget peut arrêter son plugin, et le retirer d'ici.
    if (itExact != mExact.end() && itExact->second.back().cb) {
        const auto draw = itExact->second.back().cb;
        return draw(nodeName, portName, param);
    }
    auto itWild = mWildcard.find(portName);
    if (itWild != mWildcard.end() && itWild->second.back().cb) {
        const auto draw = itWild->second.back().cb;
        return draw(nodeName, portName, param);
    }
    return false;
}

} // namespace bbfx
