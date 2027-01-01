#include "bbfx_imgui_bindings.h"
#include "../core/Language.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>

#include <OgreTexture.h>
#include <OgreTextureManager.h>

#include "ScriptPanelRegistry.h"
#include "commands/CommandManager.h"
#include "commands/EditCommands.h"
#include "../plugin/InspectorWidgetRegistry.h"
#include "../plugin/PluginManager.h"
#include "../core/Animator.h"
#include "../core/ParamSpec.h"
#include "../core/Preload.h"

namespace bbfx {

namespace {

/// L'image à dessiner, nulle tant qu'elle n'est pas arrivée. `known` devient faux si ce nom n'est pas celui d'une image.
ImTextureID pictureOf(const std::string& name, bool& known) {
    static std::set<std::string> sBroken;      // illisibles : ne pas les relire à chaque image
    known = !sBroken.contains(name);
    if (!known || !Preload::instance().readyPicture(name)) return {};
    try {
        auto& textures = Ogre::TextureManager::getSingleton();
        auto& groups = Ogre::ResourceGroupManager::getSingleton();
        auto texture = textures.getByName(name, Ogre::RGN_AUTODETECT);
        if (!texture && groups.resourceExistsInAnyGroup(name)) texture = textures.create(name, groups.findGroupContainingResource(name));
        if (!texture) {      // elle peut encore arriver : un plugin qui démarre, un nœud qui se crée
            known = false;
            return {};
        }
        texture->load();
        if (const auto id = gl::idOf(texture)) return static_cast<ImTextureID>(id);
    } catch (const Ogre::Exception&) {}
    sBroken.insert(name);
    known = false;
    return {};
}

/// Un réglage changé par le widget d'un plugin : appliqué en direct, annulable d'un seul coup quand la main le lâche.
struct WidgetEdit {
    std::string node, param;
    ParamValueSnapshot before, after;
    bool open = false;
    int moved = 0;                  // image du dernier changement

    void commit() {
        if (std::exchange(open, false) && !(before == after))
            CommandManager::instance().execute(std::make_unique<EditParamCommand>(node, param, before, after));
    }
    /// Un widget qui change sa valeur à chaque image ne remplit pas l'historique : la commande s'écrit quand elle ne bouge plus.
    void follow(const std::string& ofNode, const ParamDef& now, const ParamValueSnapshot& was) {
        const auto value = ParamValueSnapshot::of(now);
        const int frame = ImGui::GetFrameCount();
        const bool same = open && node == ofNode && param == now.name;
        if (open && !same && frame > moved + 1) commit();       // son widget n'est plus montré
        if (!(value == was)) {
            if (open && !same) commit();
            if (!open) {
                node = ofNode;
                param = now.name;
                before = was;
                open = true;
                CommandManager::instance().touch();     // le projet est modifié dès le premier geste
            }
            after = value;
            moved = frame;
        } else if (same && !ImGui::IsAnyItemActive()) commit();
    }
};

/// Dessine le widget d'un plugin ; rend faux s'il n'a pas pu.
bool drawWidget(const sol::main_function& drawFn, const std::string& nodeName, const std::string& portName, ParamDef& param) {
    // La valeur choisie va aussi à l'entrée du même nom, que le nœud lit.
    const auto toPort = [&](float value) {
        auto* animator = Animator::instance();
        auto* node = animator ? animator->getRegisteredNode(nodeName) : nullptr;
        if (!node) return;
        if (const auto it = node->getInputs().find(portName); it != node->getInputs().end()) it->second->setValue(value);
    };
    try {
        // Pass the current value and expect (changed, newValue).
        sol::protected_function_result r;
        if (param.type == ParamType::FLOAT) {
            r = drawFn(nodeName, portName, param.floatVal);
            if (r.valid()) {
                auto ret = r.get<std::tuple<bool, float>>();
                if (std::get<0>(ret)) toPort(param.floatVal = std::get<1>(ret));
                return true;
            }
        } else if (param.type == ParamType::INT) {
            r = drawFn(nodeName, portName, param.intVal);
            if (r.valid()) {
                auto ret = r.get<std::tuple<bool, int>>();
                if (std::get<0>(ret)) toPort(static_cast<float>(param.intVal = std::get<1>(ret)));
                return true;
            }
        } else if (param.type == ParamType::STRING) {
            r = drawFn(nodeName, portName, param.stringVal);
            if (r.valid()) {
                auto ret = r.get<std::tuple<bool, std::string>>();
                if (std::get<0>(ret)) param.stringVal = std::get<1>(ret);
                return true;
            }
        } else {
            r = drawFn(nodeName, portName);
            if (r.valid()) return true;
        }
    } catch (const std::exception& e) {
        std::cerr << "[bbfx.ui] inspector widget cb error on "
                    << portName << ": " << e.what() << std::endl;
    }
    return false;
}

std::vector<const char*> toCStrings(const sol::table& items,
                                       std::vector<std::string>& storage) {
    storage.clear();
    for (auto& kv : items) {
        if (kv.second.is<std::string>()) storage.push_back(kv.second.as<std::string>());
    }
    std::vector<const char*> ptrs;
    ptrs.reserve(storage.size());
    for (auto& s : storage) ptrs.push_back(s.c_str());
    return ptrs;
}

// Current plugin id for the sandbox-wrap: set by the sandbox before the
// plugin's init() runs, cleared after. Used by registerInspectorWidget
// so wildcard registrations are attributed to the right plugin.
thread_local std::string tCurrentPluginId;

} // anonymous

void registerImguiBindings(sol::state& lua) {
    sol::table bbfx = lua["bbfx"];
    sol::table ui = bbfx.get_or("ui", sol::table(lua, sol::create));
    bbfx["ui"] = ui;

    // ── Text ────────────────────────────────────────────────────────────
    ui["text"]         = [](const std::string& s) { ImGui::TextUnformatted(s.c_str()); };
    ui["textColored"]  = [](float r, float g, float b, float a, const std::string& s) {
        ImGui::TextColored(ImVec4(r, g, b, a), "%s", s.c_str());
    };
    ui["textWrapped"]  = [](const std::string& s) { ImGui::TextWrapped("%s", s.c_str()); };
    ui["textDisabled"] = [](const std::string& s) { ImGui::TextDisabled("%s", s.c_str()); };
    ui["bulletText"]   = [](const std::string& s) { ImGui::BulletText("%s", s.c_str()); };

    // ── Buttons ─────────────────────────────────────────────────────────
    ui["button"] = [](const std::string& label, sol::optional<float> w,
                       sol::optional<float> h) -> bool {
        return ImGui::Button(label.c_str(),
                              ImVec2(w.value_or(0.0f), h.value_or(0.0f)));
    };
    ui["smallButton"] = [](const std::string& label) -> bool {
        return ImGui::SmallButton(label.c_str());
    };
    ui["checkbox"] = [](const std::string& label, bool v) -> std::tuple<bool, bool> {
        bool copy = v;
        bool changed = ImGui::Checkbox(label.c_str(), &copy);
        return { changed, copy };
    };
    ui["radioButton"] = [](const std::string& label, bool active) -> bool {
        return ImGui::RadioButton(label.c_str(), active);
    };

    // ── Sliders / Inputs ────────────────────────────────────────────────
    ui["sliderFloat"] = [](const std::string& label, float v, float vmin, float vmax)
                            -> std::tuple<bool, float> {
        float copy = v;
        bool changed = ImGui::SliderFloat(label.c_str(), &copy, vmin, vmax);
        return { changed, copy };
    };
    ui["sliderInt"] = [](const std::string& label, int v, int vmin, int vmax)
                            -> std::tuple<bool, int> {
        int copy = v;
        bool changed = ImGui::SliderInt(label.c_str(), &copy, vmin, vmax);
        return { changed, copy };
    };
    ui["sliderFloat2"] = [](const std::string& label, float x, float y,
                              float vmin, float vmax)
                            -> std::tuple<bool, float, float> {
        float a[2] = { x, y };
        bool changed = ImGui::SliderFloat2(label.c_str(), a, vmin, vmax);
        return { changed, a[0], a[1] };
    };
    ui["sliderFloat3"] = [](const std::string& label, float x, float y, float z,
                              float vmin, float vmax)
                            -> std::tuple<bool, float, float, float> {
        float a[3] = { x, y, z };
        bool changed = ImGui::SliderFloat3(label.c_str(), a, vmin, vmax);
        return { changed, a[0], a[1], a[2] };
    };
    ui["sliderFloat4"] = [](const std::string& label, float x, float y, float z, float w,
                              float vmin, float vmax)
                            -> std::tuple<bool, float, float, float, float> {
        float a[4] = { x, y, z, w };
        bool changed = ImGui::SliderFloat4(label.c_str(), a, vmin, vmax);
        return { changed, a[0], a[1], a[2], a[3] };
    };
    ui["inputFloat"] = [](const std::string& label, float v, sol::optional<float> step)
                            -> std::tuple<bool, float> {
        float copy = v;
        bool changed = ImGui::InputFloat(label.c_str(), &copy, step.value_or(0.0f));
        return { changed, copy };
    };
    ui["inputInt"] = [](const std::string& label, int v, sol::optional<int> step)
                            -> std::tuple<bool, int> {
        int copy = v;
        bool changed = ImGui::InputInt(label.c_str(), &copy, step.value_or(1));
        return { changed, copy };
    };
    ui["inputText"] = [](const std::string& label, const std::string& v,
                          sol::optional<int> maxLen)
                            -> std::tuple<bool, std::string> {
        // Sans longueur, ou négative : toujours de la place pour écrire. Un texte déjà long reste entier.
        constexpr std::size_t kMost = std::size_t{1} << 20;
        const int asked = maxLen.value_or(-1);
        const std::size_t room = asked < 0 ? v.size() + 256 : std::min(static_cast<std::size_t>(asked), kMost);
        std::size_t n = std::min(v.size(), room);
        while (n > 0 && n < v.size() && (static_cast<unsigned char>(v[n]) & 0xC0) == 0x80) --n;     // jamais au milieu d'un caractère
        std::vector<char> buf(room + 1, 0);
        std::copy_n(v.data(), n, buf.data());
        const bool changed = ImGui::InputText(label.c_str(), buf.data(), buf.size());
        return { changed, changed ? std::string(buf.data()) : v };
    };

    // ── Color ───────────────────────────────────────────────────────────
    ui["colorEdit3"] = [](const std::string& label, float r, float g, float b)
                            -> std::tuple<bool, float, float, float> {
        float c[3] = { r, g, b };
        bool changed = ImGui::ColorEdit3(label.c_str(), c);
        return { changed, c[0], c[1], c[2] };
    };
    ui["colorEdit4"] = [](const std::string& label, float r, float g, float b, float a)
                            -> std::tuple<bool, float, float, float, float> {
        float c[4] = { r, g, b, a };
        bool changed = ImGui::ColorEdit4(label.c_str(), c);
        return { changed, c[0], c[1], c[2], c[3] };
    };
    ui["colorPicker3"] = [](const std::string& label, float r, float g, float b)
                            -> std::tuple<bool, float, float, float> {
        float c[3] = { r, g, b };
        bool changed = ImGui::ColorPicker3(label.c_str(), c);
        return { changed, c[0], c[1], c[2] };
    };

    // ── Combo / ListBox ─────────────────────────────────────────────────
    ui["combo"] = [](const std::string& label, int currentItem, sol::table items)
                      -> std::tuple<bool, int> {
        std::vector<std::string> storage;
        auto ptrs = toCStrings(items, storage);
        int copy = currentItem;
        bool changed = ImGui::Combo(label.c_str(), &copy,
                                      ptrs.empty() ? nullptr : ptrs.data(),
                                      static_cast<int>(ptrs.size()));
        return { changed, copy };
    };
    ui["listBox"] = [](const std::string& label, int currentItem, sol::table items,
                        sol::optional<int> heightInItems)
                      -> std::tuple<bool, int> {
        std::vector<std::string> storage;
        auto ptrs = toCStrings(items, storage);
        int copy = currentItem;
        bool changed = ImGui::ListBox(label.c_str(), &copy,
                                        ptrs.empty() ? nullptr : ptrs.data(),
                                        static_cast<int>(ptrs.size()),
                                        heightInItems.value_or(4));
        return { changed, copy };
    };

    // ── Layout ──────────────────────────────────────────────────────────
    ui["separator"] = []() { ImGui::Separator(); };
    ui["spacing"]   = []() { ImGui::Spacing();   };
    ui["sameLine"]  = [](sol::optional<float> offset, sol::optional<float> spacing) {
        ImGui::SameLine(offset.value_or(0.0f), spacing.value_or(-1.0f));
    };
    ui["newLine"]   = []() { ImGui::NewLine(); };
    ui["indent"]    = [](sol::optional<float> w) { ImGui::Indent(w.value_or(0.0f)); };
    ui["unindent"]  = [](sol::optional<float> w) { ImGui::Unindent(w.value_or(0.0f)); };
    ui["columns"]   = [](int n) { ImGui::Columns(n); };
    ui["nextColumn"]= []() { ImGui::NextColumn(); };
    ui["treeNode"]  = [](const std::string& label) -> bool {
        return ImGui::TreeNode(label.c_str());
    };
    ui["treePop"]   = []() { ImGui::TreePop(); };
    ui["collapsingHeader"] = [](const std::string& label) -> bool {
        return ImGui::CollapsingHeader(label.c_str());
    };

    // ── Image + plots ───────────────────────────────────────────────────
    // Rend vrai quand l'image est dessinée ; sa place est gardée pendant qu'elle se lit.
    ui["image"] = [](const std::string& name, float w, float h) {
        bool known = true;
        const auto id = pictureOf(name, known);
        if (id) ImGui::Image(id, ImVec2(w, h));
        else if (known) ImGui::Dummy(ImVec2(w, h));
        else ImGui::TextDisabled(tr("<texture '%s' not found>"), name.c_str());
        return id != ImTextureID{};
    };
    ui["plotLines"] = [](const std::string& label, sol::table values,
                          sol::optional<std::string> overlay,
                          sol::optional<float> scaleMin,
                          sol::optional<float> scaleMax,
                          sol::optional<float> sizeX,
                          sol::optional<float> sizeY) {
        std::vector<float> buf;
        for (auto& kv : values) {
            if (kv.second.is<double>()) buf.push_back(static_cast<float>(kv.second.as<double>()));
            else if (kv.second.is<int>()) buf.push_back(static_cast<float>(kv.second.as<int>()));
        }
        ImGui::PlotLines(label.c_str(), buf.data(), static_cast<int>(buf.size()), 0,
                          overlay ? overlay->c_str() : nullptr,
                          scaleMin.value_or(FLT_MAX),
                          scaleMax.value_or(FLT_MAX),
                          ImVec2(sizeX.value_or(0.0f), sizeY.value_or(0.0f)));
    };
    ui["plotHistogram"] = [](const std::string& label, sol::table values,
                                sol::optional<std::string> overlay,
                                sol::optional<float> scaleMin,
                                sol::optional<float> scaleMax,
                                sol::optional<float> sizeX,
                                sol::optional<float> sizeY) {
        std::vector<float> buf;
        for (auto& kv : values) {
            if (kv.second.is<double>()) buf.push_back(static_cast<float>(kv.second.as<double>()));
            else if (kv.second.is<int>()) buf.push_back(static_cast<float>(kv.second.as<int>()));
        }
        ImGui::PlotHistogram(label.c_str(), buf.data(), static_cast<int>(buf.size()), 0,
                              overlay ? overlay->c_str() : nullptr,
                              scaleMin.value_or(FLT_MAX),
                              scaleMax.value_or(FLT_MAX),
                              ImVec2(sizeX.value_or(0.0f), sizeY.value_or(0.0f)));
    };
    ui["progressBar"] = [](float fraction, sol::optional<std::string> overlay,
                              sol::optional<float> sizeX,
                              sol::optional<float> sizeY) {
        ImGui::ProgressBar(fraction,
                            ImVec2(sizeX.value_or(-1.0f), sizeY.value_or(0.0f)),
                            overlay ? overlay->c_str() : nullptr);
    };

    // ── Tabs / popups / tooltips ────────────────────────────────────────
    ui["beginTabBar"]  = [](const std::string& id) -> bool {
        return ImGui::BeginTabBar(id.c_str());
    };
    ui["endTabBar"]    = []() { ImGui::EndTabBar(); };
    ui["beginTabItem"] = [](const std::string& label) -> bool {
        return ImGui::BeginTabItem(label.c_str());
    };
    ui["endTabItem"]   = []() { ImGui::EndTabItem(); };
    ui["beginPopup"]   = [](const std::string& id) -> bool {
        return ImGui::BeginPopup(id.c_str());
    };
    ui["endPopup"]     = []() { ImGui::EndPopup(); };
    ui["openPopup"]    = [](const std::string& id) { ImGui::OpenPopup(id.c_str()); };
    ui["closeCurrentPopup"] = []() { ImGui::CloseCurrentPopup(); };
    ui["tooltip"]      = [](const std::string& s) {
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", s.c_str());
    };

    // ── Registration API — panels & inspector widgets ───────────────────
    ui["registerPanel"] = [](const std::string& title, sol::main_function drawFn) {
        ScriptPanelRegistry::instance().registerPanel(tCurrentPluginId, title, std::move(drawFn));
    };
    ui["unregisterPanel"] = [](const std::string& title) {
        // Un plugin ne retire que les siens.
        ScriptPanelRegistry::instance().unregisterPanel(title, tCurrentPluginId);
    };
    ui["registerInspectorWidget"] = [](const std::string& portName, sol::main_function drawFn) {
        // Wildcard registration (matches any node type that has a port
        // with that name). Narrow node-type-scoped registration lands
        // later if needed — the registry already supports it.
        InspectorWidgetRegistry::instance().registerForPortWildcard(
            tCurrentPluginId, portName,
            [drawFn](const std::string& nodeName, const std::string& portName,
                      ParamDef& param) -> bool {
                static WidgetEdit edit;
                const auto was = ParamValueSnapshot::of(param);
                const bool drawn = drawWidget(drawFn, nodeName, portName, param);
                edit.follow(nodeName, param, was);
                return drawn;
            });
    };

    PluginManager::instance().setPanelsHook([](const std::string& pluginId) {
        ScriptPanelRegistry::instance().unregisterByPlugin(pluginId);
    });
    ui["_unregisterAllForPlugin"] = [](const std::string& pluginId) {
        ScriptPanelRegistry::instance().unregisterByPlugin(pluginId);
        InspectorWidgetRegistry::instance().unregisterByPlugin(pluginId);
    };

    // Exposed so the sandbox wrapper can set the current-plugin context
    // around a plugin's init() call. Not called by user Lua.
    ui["_setCurrentPluginId"] = [](const std::string& id) {
        tCurrentPluginId = id;
    };
    ui["_clearCurrentPluginId"] = []() {
        tCurrentPluginId.clear();
    };
}

} // namespace bbfx
