#include "../ToastSystem.h"
#include "../../core/Language.h"
#include "InspectorPanel.h"
#include "PanelText.h"
#include "../../core/Animator.h"
#include "../../core/AnimationNode.h"
#include "../../core/AnimationPort.h"
#include "../../core/KnownCode.h"
#include "../../core/PrimitiveNodes.h"
#include "../commands/CommandManager.h"
#include "../commands/EditCommands.h"
#include "../commands/NodeCommands.h"
#include "../commands/LinkCommands.h"
#include "../commands/SceneCommands.h"
#include "../commands/TransformCommands.h"
#include "../../core/Stage.h"
#include "../../core/ParamSpec.h"
#include "../ResourceEnumerator.h"
#include "../TextureThumbnailCache.h"
#include "../nodes/SceneNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../nodes/ShotNode.h"
#include "../project/NodeState.h"
#include "../nodes/StepSequencerNode.h"
#include "../../midi/MidiLearnManager.h"
#include "../../plugin/InspectorWidgetRegistry.h"
#include "../../core/LuaAnimationNode.h"

#include <imgui.h>
#include <imgui_stdlib.h>
#include <utility>
#include <sol/sol.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <optional>
#include <unordered_map>

namespace bbfx {

namespace {

constexpr const char* kHandHint = trLater("Double-click: type a value\nRight-click: Timeline, MIDI Learn");

bool sTypingStarted = false;      // un double-clic vient d'ouvrir la saisie, à cette image

/// Premier clic d'un double-clic : quel curseur, quand, sa valeur d'avant, et la commande que ce clic a laissée.
struct FirstClick {
    ImGuiID item = 0;
    double at = 0.0, before = 0.0;
    std::optional<std::pair<CommandManager::Revision, CommandManager::Revision>> kept;      // avant et après elle
};
FirstClick sFirst;

/// Garde une édition finie. Celle du premier clic d'un double-clic pourra se retirer.
void keepEdit(ImGuiID item, std::unique_ptr<Command> command) {
    auto& history = CommandManager::instance();
    const auto before = history.revision();
    history.execute(std::move(command));
    if (sFirst.item == item) sFirst.kept.emplace(before, history.revision());
}

/// Dessine un curseur ; un double-clic ouvre la saisie, sur la valeur d'avant le premier clic.
template<class T, class Draw>
bool typedOnDoubleClick(const char* id, T& value, Draw draw) {
    sTypingStarted = false;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const bool over = ImGui::IsWindowHovered()
        && ImGui::IsMouseHoveringRect(at, {at.x + ImGui::CalcItemWidth(), at.y + ImGui::GetFrameHeight()});
    const bool twice = over && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
    const ImGuiID item = ImGui::GetID(id);
    if (over && !twice && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) sFirst = {item, ImGui::GetTime(), static_cast<double>(value), std::nullopt};
    if (!twice) return draw();
    // Le premier clic avait déplacé ce curseur : il ne compte plus, ni ici ni dans l'annulation. S'il a servi à
    // autre chose (fermer un menu, finir une saisie), il n'y a rien à reprendre.
    if (sFirst.item == item && ImGui::GetTime() - sFirst.at <= ImGui::GetIO().MouseDoubleClickTime) {
        auto& history = CommandManager::instance();
        if (sFirst.kept && history.revision() == sFirst.kept->second) history.withdraw(sFirst.kept->first);
        value = static_cast<T>(sFirst.before);
    }
    sTypingStarted = true;
    // La saisie d'ImGui s'ouvre par Ctrl + clic.
    auto& io = ImGui::GetIO();
    const bool ctrl = std::exchange(io.KeyCtrl, true);
    draw();
    io.KeyCtrl = ctrl;
    return true;
}

/// Nom d'un réglage, tel qu'on le lit : celui de la langue choisie, sinon celui que donne le nœud.
std::string nameOf(const std::string& type, const ParamDef& param) {
    if (type == "ControlsNode" && param.name != "knobs") return Language::instance().knobName(param.name, param.displayLabel());
    auto own = Language::instance().portName(type, param.name);
    return own != param.name ? own : tr(param.displayLabel());
}

void rangeTip(const ParamDef& param, const std::string& help) {
    if (!ImGui::IsItemHovered()) return;
    const char* number = param.type == ParamType::INT ? "%.0f" : "%.2f";
    char lowest[32], highest[32];
    std::snprintf(lowest, sizeof(lowest), number, param.minVal);
    std::snprintf(highest, sizeof(highest), number, param.maxVal);
    ImGui::SetTooltip("%s%s%s [%s - %s]\n%s", help.c_str(), help.empty() ? "" : "\n\n",
                      param.name.c_str(), lowest, highest, tr(kHandHint));
}

/// Plage d'un curseur : elle s'ouvre jusqu'à une valeur écrite au-delà, et ne bouge pas tant qu'on tient le bouton de la souris.
std::pair<float, float> openedRange(const std::string& id, float value, float low, float high) {
    static std::unordered_map<ImGuiID, std::pair<float, float>> ranges;
    auto& range = ranges[ImGui::GetID(id.c_str())];
    const bool held = ImGui::IsMouseDown(ImGuiMouseButton_Left) && !ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if (!held || range.first == range.second) range = {std::min(low, value), std::max(high, value)};
    return range;
}

} // namespace

InspectorPanel::InspectorPanel(sol::state& lua) : mLua(lua) {}

void InspectorPanel::endPreview() {
    const Preview preview = std::exchange(mPreview, {});
    auto* node = preview.shown.empty() ? nullptr : Animator::instance()->getRegisteredNode(preview.node);
    auto* param = node && node->getParamSpec() ? node->getParamSpec()->getParam(preview.param) : nullptr;
    if (!param) return;
    param->stringVal = preview.original;
    node->portsFollow(*param);
}

/// Range le réglage commun de plusieurs nœuds : une commande, de leurs valeurs d'avant à celles du moment.
void InspectorPanel::keepBatch() {
    const Batch batch = std::exchange(mBatch, {});
    std::unique_ptr<CompoundCommand> all;
    for (const auto& [name, before] : batch.before) {
        auto* node = Animator::instance()->getRegisteredNode(name);
        if (!node || !node->getInputs().contains(batch.port)) continue;
        const float now = node->getInputs().at(batch.port)->getValue();
        if (now == before) continue;
        if (!all) all = std::make_unique<CompoundCommand>(trWith("Batch set {}", Language::instance().portName(node->getTypeName(), batch.port)));
        all->add(std::make_unique<EditPortValueCommand>(name, batch.port, before, now));
    }
    if (all) CommandManager::instance().execute(std::move(all));
}

void InspectorPanel::closeEdit() {
    endPreview();
    keepBatch();
    auto& history = CommandManager::instance();
    const auto settingOf = [](const std::string& name, const std::string& setting) -> ParamDef* {
        auto* node = name.empty() ? nullptr : Animator::instance()->getRegisteredNode(name);
        return node && node->getParamSpec() ? node->getParamSpec()->getParam(setting) : nullptr;
    };
    const Typed typed = std::exchange(mTyped, {});
    if (const auto* param = settingOf(typed.node, typed.param); param && param->stringVal != typed.text) {
        const auto before = ParamValueSnapshot::of(*param);
        auto after = before;
        after.s = typed.text;
        history.execute(std::make_unique<EditParamCommand>(typed.node, typed.param, before, after));
    }
    const Edit edit = std::exchange(mEdit, {});
    if (edit.node.empty() || (edit.node == typed.node && edit.name == typed.param)) return;        // un texte tapé vient d'être gardé
    if (edit.setting) {
        if (const auto* param = settingOf(edit.node, edit.name); param && ParamValueSnapshot::of(*param) != edit.from)
            history.execute(std::make_unique<EditParamCommand>(edit.node, edit.name, edit.from, ParamValueSnapshot::of(*param)));
        return;
    }
    auto* node = Animator::instance()->getRegisteredNode(edit.node);     // parti avec son projet : rien à garder
    if (!node) return;
    if (const auto port = node->getInputs().find(edit.name); port != node->getInputs().end() && port->second->getValue() != edit.value)
        history.execute(std::make_unique<EditPortValueCommand>(edit.node, edit.name, edit.value, port->second->getValue()));
}

void InspectorPanel::renameNode(const std::string& from, const std::string& to) {
    for (auto* name : {&mEdit.node, &mTyped.node, &mPreview.node, &mLuaSourceNode}) if (*name == from) *name = to;
    if (auto value = mBatch.before.extract(from); !value.empty()) { value.key() = to; mBatch.before.insert(std::move(value)); }
    if (auto draft = mLuaDrafts.extract(from); !draft.empty()) { draft.key() = to; mLuaDrafts.insert(std::move(draft)); }
}

void InspectorPanel::forgetNode(const std::string& name) {
    if (mEdit.node == name) mEdit = {};
    if (mTyped.node == name) mTyped = {};
    if (mPreview.node == name) mPreview = {};
    mBatch.before.erase(name);
    mLuaDrafts.erase(name);
    if (mLuaSourceNode != name) return;
    mLuaSourceNode.clear();
    mLuaError.clear();
    mLuaModified = false;
}

void InspectorPanel::render() {
    sTypingStarted = false;
    if (!ImGui::Begin(trLabel("Inspector"))) {      // replié, ou derrière un autre onglet
        closeEdit();
        ImGui::End();
        return;
    }

    if (mSelectedNode.empty()) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled(tr("Click an object in the 3D view, or a node in the graph: its settings appear here."));
        ImGui::PopTextWrapPos();
        ImGui::End();
        return;
    }

    // ── Multi-selection header ───────────────────────────────────────────────
    if (mSelectedNodes.size() > 1) {
        ImGui::TextColored({1.0f, 0.8f, 0.2f, 1.0f}, tr("%d nodes selected"),
                           static_cast<int>(mSelectedNodes.size()));
        ImGui::Separator();
        for (auto& name : mSelectedNodes) {
            ImGui::BulletText("%s", name.c_str());
        }
        ImGui::Separator();

        // Check if all selected nodes are the same type — if so, show common float params
        auto* animator = Animator::instance();
        if (animator) {
            std::string commonType;
            bool sameType = true;
            for (auto& name : mSelectedNodes) {
                auto* n = animator->getRegisteredNode(name);
                if (!n) { sameType = false; break; }
                if (commonType.empty()) commonType = n->getTypeName();
                else if (n->getTypeName() != commonType) { sameType = false; break; }
            }

            if (sameType && !commonType.empty()) {
                ImGui::TextDisabled(tr("Common type: %s"), Language::instance().nodeName(commonType).c_str());
                ImGui::Separator();

                // Show float ports of the primary node as editable — changes apply to all
                auto* primaryNode = animator->getRegisteredNode(mSelectedNode);
                if (primaryNode) {
                    for (const auto& [name, port] : primaryNode->getInputs()) {
                        const std::string& pname = name;
                        if (port->isLinkOnly() || pname == "dt" || pname == "beat" || pname == "beatFrac") continue;
                        const std::string title = Language::instance().portName(commonType, pname);
                        const std::string label = title + "###" + pname + "##batch";
                        if (pname == "enabled") {
                            bool on = primaryNode->isEnabled();
                            if (ImGui::Checkbox(label.c_str(), &on)) {
                                auto all = std::make_unique<CompoundCommand>(trWith("Batch set {}", title));
                                for (const auto& one : mSelectedNodes) all->add(std::make_unique<SetEnabledCommand>(one, animator->getRegisteredNode(one)->isEnabled(), on));
                                CommandManager::instance().execute(std::move(all));
                            }
                            continue;
                        }
                        float val = port->getValue();
                        // Sans plage connue, un curseur dont la fin suivrait la valeur s'emballerait.
                        const auto known = primaryNode->knownRange(pname);
                        const auto range = known ? openedRange(label, val, known->first, known->second) : std::pair{0.0f, 0.0f};
                        ImGui::BeginDisabled(!animator->getSourceNodes(port).empty());
                        const bool moved = known ? ImGui::SliderFloat(label.c_str(), &val, range.first, range.second)
                                                 : ImGui::DragFloat(label.c_str(), &val, std::max(0.01f, std::abs(val) * 0.01f));
                        const auto eachInput = [&](const std::function<void(const std::string&, AnimationPort&)>& act) {
                            for (const auto& one : mSelectedNodes)
                                if (auto& inputs = animator->getRegisteredNode(one)->getInputs(); inputs.contains(pname) && animator->getSourceNodes(inputs.at(pname)).empty())
                                    act(one, *inputs.at(pname));
                        };
                        if (ImGui::IsItemActivated()) {
                            closeEdit();
                            mBatch.port = pname;
                            eachInput([&](const std::string& one, AnimationPort& input) { mBatch.before[one] = input.getValue(); });
                        }
                        if (moved) eachInput([&](const std::string&, AnimationPort& input) { input.setValue(val); });
                        if (ImGui::IsItemDeactivated() && mBatch.port == pname) keepBatch();
                        ImGui::EndDisabled();
                    }
                }
            }
        }

        ImGui::End();
        return;
    }

    auto* animator = Animator::instance();
    if (!animator) { ImGui::End(); return; }

    auto* node = animator->getRegisteredNode(mSelectedNode);
    if (!node) {
        ImGui::TextDisabled(tr("Node not found: %s"), mSelectedNode.c_str());
        mSelectedNode.clear();
        ImGui::End();
        return;
    }

    // ── Header ───────────────────────────────────────────────────────────────
    ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, "%s", Language::instance().nodeName(node->getTypeName()).c_str());
    if (const auto tip = Language::instance().nodeTip(node->getTypeName()); !tip.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("  %s", mSelectedNode.c_str());
    if (!node->getErrorText().empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        ImGui::TextWrapped("%s", node->getErrorText().c_str());
        ImGui::PopStyleColor();
    }
    ImGui::Separator();

    renderOwnControls();

    // Un champ appartient à son nœud : le texte tapé pour l'un ne passe jamais à l'autre.
    ImGui::PushID(mSelectedNode.c_str());
    if (node->getParamSpec() && !node->getParamSpec()->empty()) renderParamSpec();
    renderFloatPorts();
    ImGui::PopID();
    ImGui::Separator();
    renderLuaEditor();

    // ── FX Stack: Applied Effects (for SceneObjectNode) ─────────────────────
    if (node->getTypeName() == "SceneObjectNode") {
        ImGui::Separator();
        ImGui::TextColored({0.5f, 1.0f, 0.5f, 1.0f}, tr("Applied Effects"));

        // Tout nœud relié à la sortie `entity` de l'objet agit sur lui.
        std::vector<std::string> fxNodes;
        for (const auto& link : animator->getLinks())
            if (link.fromNode == mSelectedNode && link.fromPort == "entity" && link.toPort == "entity") fxNodes.push_back(link.toNode);

        // Quick-apply FX button "+"
        ImGui::SameLine();
        if (ImGui::SmallButton("+##addFx")) {
            ImGui::OpenPopup("QuickApplyFX");
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Add effect to this object"));
        if (ImGui::BeginPopup("QuickApplyFX")) {
            static int qfxCounter = 0;
            auto quickApply = [&](const std::string& typeName) {
                std::string fxName = Animator::instance()->uniqueNodeName(
                    typeName + "_" + std::to_string(++qfxCounter));
                auto compound = std::make_unique<CompoundCommand>(trWith("Quick apply {}", Language::instance().nodeName(typeName)));
                // Un effet vit dans la scène de l'objet qu'il transforme, à l'écran ou non.
                const auto& stage = node->getStage();
                compound->add(std::make_unique<CreateNodeCommand>(typeName, fxName, mLua, nlohmann::json{{"scene", stage ? stage->getName() : std::string()}}));
                compound->add(std::make_unique<CreateLinkCommand>(mSelectedNode, "entity", fxName, "entity"));
                CommandManager::instance().execute(std::move(compound));
            };
            for (const char* type : {"PerlinFxNode", "WaveVertexShader", "TextureNode", "MaterialNode"})
                if (ImGui::MenuItem(Language::instance().nodeLabel(type).c_str())) quickApply(type);
            ImGui::EndPopup();
        }

        if (fxNodes.empty()) {
            ImGui::TextDisabled(tr("No effects applied"));
        } else {
            int movedFrom = -1, movedTo = -1;       // ligne lâchée ailleurs, à cette image
            for (int fi = 0; fi < static_cast<int>(fxNodes.size()); ++fi) {
                auto& fxName = fxNodes[fi];
                auto* fxNode = animator->getRegisteredNode(fxName);
                if (!fxNode) continue;
                ImGui::PushID(fxName.c_str());

                // Poignée : la ligne se glisse à sa nouvelle place, le dernier effet l'emporte à l'image.
                const auto& gaps = ImGui::GetStyle();
                ImGui::InvisibleButton("##grip", {ImGui::CalcTextSize("::").x, ImGui::GetFrameHeight()});
                const ImVec2 grip = ImGui::GetItemRectMin();
                auto* draw = ImGui::GetWindowDrawList();
                draw->AddText({grip.x, grip.y + gaps.FramePadding.y}, ImGui::GetColorU32(ImGuiCol_TextDisabled), "::");
                const bool dropped = ImGui::IsItemDeactivated();
                if (dropped || ImGui::IsItemActive()) {
                    const float row = ImGui::GetFrameHeightWithSpacing();
                    const int away = static_cast<int>(std::floor((ImGui::GetMousePos().y - grip.y) / row));
                    const int to = std::clamp(fi + away, 0, static_cast<int>(fxNodes.size()) - 1);
                    const float y = grip.y + static_cast<float>(to > fi ? to - fi + 1 : to - fi) * row - gaps.ItemSpacing.y * 0.5f;
                    if (to != fi) draw->AddLine({grip.x, y}, {grip.x + ImGui::GetContentRegionAvail().x, y}, ImGui::GetColorU32(ImGuiCol_DragDropTarget), 2.0f);
                    if (dropped && to != fi) { movedFrom = fi; movedTo = to; }
                } else if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip(tr("Drag to reorder"));
                }
                ImGui::SameLine();

                // Enable/disable toggle
                bool en = fxNode->isEnabled();
                if (ImGui::Checkbox("##en", &en)) {
                    CommandManager::instance().execute(
                        std::make_unique<SetEnabledCommand>(fxName, !en, en));
                }
                ImGui::SameLine();

                // Le bouton X garde sa place : le nom du nœud s'abrège, puis celui de sa sorte.
                const float room = ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("X").x - gaps.FramePadding.x * 2.0f - gaps.ItemSpacing.x;
                const std::string kind = fitText(Language::instance().nodeName(fxNode->getTypeName()), room);
                ImGui::TextColored({0.7f, 0.7f, 1.0f, 1.0f}, "%s", kind.c_str());
                bool reading = ImGui::IsItemHovered();
                if (const float left = room - ImGui::CalcTextSize(kind.c_str()).x - gaps.ItemSpacing.x; left > ImGui::CalcTextSize("abc..").x) {
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s", fitText(fxName, left).c_str());
                    reading = reading || ImGui::IsItemHovered();
                }
                if (reading) ImGui::SetTooltip("%s", (Language::instance().nodeName(fxNode->getTypeName()) + "\n" + fxName).c_str());

                // Unlink button
                ImGui::SameLine();
                if (ImGui::SmallButton("X")) {
                    CommandManager::instance().execute(
                        std::make_unique<DeleteLinkCommand>(mSelectedNode, "entity", fxName, "entity"));
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Unlink FX"));

                ImGui::PopID();
            }

            if (movedFrom >= 0) {
                const std::string one = fxNodes[static_cast<std::size_t>(movedFrom)];
                fxNodes.erase(fxNodes.begin() + movedFrom);
                fxNodes.insert(fxNodes.begin() + movedTo, one);
                orderEffects(mSelectedNode, fxNodes);
            }
        }
    }

    // Transform offsets display + reset (SceneObjectNode only)
    auto* selNode = Animator::instance() ? Animator::instance()->getRegisteredNode(mSelectedNode) : nullptr;
    if (selNode && selNode->getTypeName() == "SceneObjectNode") {
        auto* soNode = dynamic_cast<SceneObjectNode*>(selNode);
        if (soNode) {
            ImGui::Separator();

            // Priorité et décalages : chaque geste s'annule.
            struct State { Placement at; bool graphFirst; };
            const auto change = [&](const std::string& title, const std::function<void(SceneObjectNode&)>& act) {
                const auto state = [soNode] { return State{placementOf(*soNode), soNode->isDAGPriority()}; };
                const State before = state();
                act(*soNode);
                const State after = state();
                const auto put = [name = mSelectedNode](const State& wanted) {
                    return [name, wanted] {
                        auto* object = dynamic_cast<SceneObjectNode*>(Animator::instance()->getRegisteredNode(name));
                        if (!object) return;
                        object->setDAGPriority(wanted.graphFirst);
                        place(*object, wanted.at);
                        object->onLinkChanged();        // à l'image tout de suite
                    };
                };
                CommandManager::instance().execute(std::make_unique<LambdaCommand>(title, put(after), put(before)));
            };
            const std::string moved = trWith("Transform {}", mSelectedNode);

            bool dagPri = soNode->isDAGPriority();
            if (ImGui::Checkbox(trLabel("DAG Priority"), &dagPri)) change(tr("DAG Priority"), [dagPri](SceneObjectNode& o) { o.setDAGPriority(dagPri); });
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(tr("When ON, DAG animations override gizmo offsets on linked axes.\nWhen OFF, gizmo offsets apply fully on all axes."));

            auto op = soNode->getOffsetPos();
            auto or_ = soNode->getOffsetRot();
            auto os = soNode->getOffsetScale();
            bool hasOffset = (op != Ogre::Vector3::ZERO || or_ != Ogre::Vector3::ZERO ||
                              os != Ogre::Vector3::UNIT_SCALE);
            if (hasOffset) {
                ImGui::TextDisabled(tr("Transform Offsets"));
                // Position
                ImGui::Text(tr("Pos:   %.2f, %.2f, %.2f"), op.x, op.y, op.z);
                ImGui::SameLine();
                if (ImGui::SmallButton("X##resetPos")) change(moved, [](SceneObjectNode& o) { o.resetOffsetPos(); });
                // Rotation
                ImGui::Text(tr("Rot:   %.1f, %.1f, %.1f"), or_.x, or_.y, or_.z);
                ImGui::SameLine();
                if (ImGui::SmallButton("X##resetRot")) change(moved, [](SceneObjectNode& o) { o.resetOffsetRot(); });
                // Scale
                ImGui::Text(tr("Scale: %.2f, %.2f, %.2f"), os.x, os.y, os.z);
                ImGui::SameLine();
                if (ImGui::SmallButton("X##resetScl")) change(moved, [](SceneObjectNode& o) { o.resetOffsetScale(); });
                // Global reset
                if (ImGui::SmallButton(trLabel("Reset All"))) change(moved, [](SceneObjectNode& o) { o.resetOffsets(); });
            }
        }
    }

    ImGui::Separator();
    renderRenameDelete();

    ImGui::End();
}

void InspectorPanel::renderShot(ShotNode& shot) {
    if (ImGui::Button(trLabel("Play"))) shot.cue(0.0);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Shows this shot now, even while paused."));
    const auto& kind = shot.getParamSpec()->getParam("kind")->stringVal;
    // Reprendre la vue : tout ce que le geste change revient d'un seul Ctrl+Z.
    const auto change = [&](const char* title, const std::function<void(ShotNode&)>& act) {
        const auto before = captureNode(shot);
        act(shot);
        const auto after = captureNode(shot);
        const auto put = [name = shot.getName()](const nlohmann::json& state) {
            return [name, state] { if (auto* node = Animator::instance()->getRegisteredNode(name)) applyNodeState(*node, state); };
        };
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(title, put(after), put(before)));
    };
    // La vue 3D ne montre qu'une scène : le plan d'une autre n'a rien à y prendre.
    const bool seen = shot.getStage() == Stages::instance().getMix().to;
    const auto take = [&](const char* label, ShotNode::Take which, const char* tip) {
        ImGui::SameLine();
        ImGui::BeginDisabled(!seen);
        if (ImGui::Button(trLabel(label))) {
            const auto* camera = shot.getScene()->getCamera("MainCamera");
            change(tr("Take the view"), [&](ShotNode& s) {
                s.takeView(camera->getDerivedPosition(), camera->getDerivedDirection(), camera->getFOVy().valueDegrees(), which);
            });
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", seen ? tr(tip) : tr("Show the scene of this shot first."));
    };
    if (kind == "path") {
        take(trLater("Add this view"), ShotNode::Take::Point, trLater("The path goes through where the 3D view is now."));
        const auto points = shot.getPoints();
        ImGui::SameLine();
        ImGui::BeginDisabled(points.empty());
        if (ImGui::Button(trLabel("Clear"))) change(tr("Clear the path"), [](ShotNode& s) { s.clearPoints(); });
        ImGui::EndDisabled();
        ImGui::TextDisabled(tr("%d points"), static_cast<int>(points.size()));
        return;
    }
    take(trLater("Take this view"), ShotNode::Take::Start, trLater("The shot starts where the 3D view is now."));
    if (kind != "fixed" && kind != "top") take(trLater("End here"), ShotNode::Take::End, trLater("The shot ends where the 3D view is now."));
}

void InspectorPanel::renderOwnControls() {
    auto* node = Animator::instance()->getRegisteredNode(mSelectedNode);
    if (const auto* scene = dynamic_cast<SceneNode*>(node)) {
        const bool shown = scene->isShown();
        ImGui::BeginDisabled(shown || !scene->isEnabled());
        if (ImGui::Button(trLabel("Show now"))) scene->show();
        ImGui::SameLine();
        if (ImGui::Button(trLabel("On the next bar"))) scene->show(4);
        ImGui::EndDisabled();
        const auto members = SceneNode::members(mSelectedNode);
        ImGui::TextDisabled(tr("%s, %d nodes"), shown ? tr("On screen") : tr("Not on screen"), static_cast<int>(members.size()));
        return;
    }
    if (auto* shot = dynamic_cast<ShotNode*>(node)) { renderShot(*shot); return; }
    auto* sequencer = dynamic_cast<StepSequencerNode*>(node);
    if (!sequencer) return;

    const std::string playing = sequencer->getPattern();
    static std::string edited, owner;
    if (owner != mSelectedNode) { owner = mSelectedNode; edited = playing; }
    ImGui::TextDisabled(tr("Pattern (the one that plays is underlined)"));
    for (const auto& name : StepSequencerNode::patternNames()) {
        if (ImGui::Selectable(name.c_str(), name == edited, 0, {ImGui::GetFontSize() * 1.3f, 0.0f})) edited = name;
        if (name == playing) {
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddLine({a.x, b.y}, b, IM_COL32(0, 255, 255, 255), 2.0f);
        }
        ImGui::SameLine();
    }
    ImGui::NewLine();

    const int steps = sequencer->getSteps();
    const auto change = [this, sequencer](int track, int step, int force) {
        const std::string before = sequencer->getText(edited);
        sequencer->setStep(edited, track, step, force);
        const std::string after = sequencer->getText(edited);
        const auto put = [node = mSelectedNode, pattern = edited](const std::string& text) {
            return [node, pattern, text] {
                if (auto* s = dynamic_cast<StepSequencerNode*>(Animator::instance()->getRegisteredNode(node))) s->setText(pattern, text);
            };
        };
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Pattern {}", edited), put(after), put(before)));
    };
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 corner = ImGui::GetCursorScreenPos();
    const float kRow = std::max(18.0f, ImGui::GetTextLineHeight() + 2.0f), kLabel = std::max(14.0f, ImGui::CalcTextSize("8").x + 6.0f);
    const float cell = std::max(6.0f, (ImGui::GetContentRegionAvail().x - kLabel) / static_cast<float>(steps));
    for (int track = 0; track < StepSequencerNode::kTracks; ++track) {
        const float y = corner.y + static_cast<float>(track) * kRow;
        const std::string number = std::to_string(track + 1);
        draw->AddText({corner.x, y + 1.0f}, IM_COL32(150, 150, 150, 255), number.c_str());
        for (int step = 0; step < steps; ++step) {
            const float x = corner.x + kLabel + static_cast<float>(step) * cell;
            const int force = sequencer->getStep(edited, track, step);
            const bool now = edited == playing && step == sequencer->getPlayedStep();
            draw->AddRectFilled({x + 1, y + 1}, {x + cell - 1, y + kRow - 1}, step / 4 % 2 ? IM_COL32(58, 58, 64, 255) : IM_COL32(42, 42, 48, 255), 2.0f);
            if (force > 0) {
                const float h = (kRow - 2.0f) * static_cast<float>(force) / 9.0f;
                draw->AddRectFilled({x + 1, y + kRow - 1 - h}, {x + cell - 1, y + kRow - 1}, now ? IM_COL32(255, 255, 255, 255) : IM_COL32(0, 190, 190, 255), 2.0f);
            }
            if (now) draw->AddRect({x + 1, y + 1}, {x + cell - 1, y + kRow - 1}, IM_COL32(255, 255, 255, 160), 2.0f);
        }
    }
    ImGui::InvisibleButton("##steps", {kLabel + cell * static_cast<float>(steps), kRow * StepSequencerNode::kTracks});
    if (ImGui::IsItemHovered()) {
        const ImVec2 mouse = ImGui::GetMousePos();
        const int step = static_cast<int>((mouse.x - corner.x - kLabel) / cell), track = static_cast<int>((mouse.y - corner.y) / kRow);
        if (mouse.x >= corner.x + kLabel && step < steps && track < StepSequencerNode::kTracks) {
            const int force = sequencer->getStep(edited, track, step);
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) change(track, step, force > 0 ? 0 : 9);
            const float wheel = ImGui::GetIO().MouseWheel;
            if (wheel != 0.0f && force > 0) change(track, step, std::clamp(force + (wheel > 0.0f ? 1 : -1), 1, 9));
            ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
            ImGui::SetTooltip(tr("Track %d, step %d: force %d\nClick: on or off. Wheel: force."), track + 1, step + 1, force);
        }
    }
}

void InspectorPanel::renderParamSpec() {
    auto* animator = Animator::instance();
    auto* node = animator->getRegisteredNode(mSelectedNode);
    if (!node || !node->getParamSpec()) return;

    auto* spec = node->getParamSpec();
    ImGui::TextDisabled(tr("Parameters"));

    const std::string nodeType = node->getTypeName();
    // Début des valeurs : après le plus long nom, sans dépasser le milieu du panneau.
    float column = 120.0f;
    for (const auto& param : spec->getParams())
        column = std::max(column, ImGui::CalcTextSize(nameOf(nodeType, param).c_str()).x + ImGui::GetStyle().WindowPadding.x + ImGui::GetStyle().ItemSpacing.x);
    column = std::min(column, std::max(120.0f, 0.55f * ImGui::GetWindowWidth()));

    for (auto& param : spec->getParams()) {
        if (param.hidden) continue;
        const std::string label = nameOf(nodeType, param);
        const std::string help = Language::instance().portHelp(nodeType, param.name, param.tooltip);
        const std::string tip = Language::instance().portTip(nodeType, param.name, param.tooltip);
        std::string id = "##ps_" + param.name;
        // Un nom plus long que sa colonne est abrégé : il se lit entier au survol.
        const auto writeName = [&] {
            const std::string fitted = fitText(label, column - ImGui::GetCursorPosX() - ImGui::GetStyle().ItemSpacing.x);
            ImGui::TextUnformatted(fitted.c_str());
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && (fitted != label || !tip.empty())) ImGui::SetTooltip("%s", fitted == label ? tip.c_str() : (label + (tip.empty() ? "" : "\n") + tip).c_str());
            ImGui::SameLine(column);
        };
        const auto fitButton = [](const std::string& text) { return fitText(text, ImGui::GetContentRegionAvail().x - ImGui::GetStyle().FramePadding.x * 2.0f); };

        // v3.5 Lot C: plugin-contributed custom widget hook. If a plugin (via
        // bbfx.ui.registerInspectorWidget, landing in Lot P) registered a
        // widget for this node-type/port, let it draw and skip the built-in
        // widget below. The registry is empty by default, so builtins are
        // unaffected.
        if (InspectorWidgetRegistry::instance().tryDraw(
                nodeType, mSelectedNode, param.name, param)) {
            continue;
        }

        // v3.5.2 Sprint S6 Lot W: readOnly mirror short-circuit. Render label +
        // disabled value text, ignore the type-specific interactive widget. Used
        // for output mirrors (target_entity, material_out, texture_out, etc.).
        if (param.readOnly) {
            writeName();
            std::string display;
            switch (param.type) {
                case ParamType::FLOAT: display = std::to_string(param.floatVal); break;
                case ParamType::INT:   display = std::to_string(param.intVal); break;
                case ParamType::BOOL:  display = param.boolVal ? tr("true") : tr("false"); break;
                default:               display = param.stringVal.empty() ? tr("(empty)") : param.stringVal; break;
            }
            ImGui::TextDisabled("%s", display.c_str());
            if (!tip.empty() && ImGui::IsItemHovered()) {
                ImGui::SetTooltip(tr("%s\n(read-only mirror)"), tip.c_str());
            } else if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(tr("%s (read-only mirror)"), param.name.c_str());
            }
            continue;
        }

        // L'objet qui porte celui-ci se choisit dans une liste ; la commande garde sa place à l'image.
        if (const auto* object = dynamic_cast<const SceneObjectNode*>(node); object && param.name == "parent_node") {
            writeName();
            ImGui::SetNextItemWidth(-1.0f);
            const auto shown = param.stringVal.empty() ? std::string(tr("(none)")) : object->getCarrier() ? param.stringVal : trWith("{} (missing)", param.stringVal);
            const auto choose = [&](const std::string& carrier) {
                if (carrier != param.stringVal)
                    CommandManager::instance().execute(std::make_unique<ReparentNodeCommand>(mSelectedNode, carrier));
            };
            if (ImGui::BeginCombo(id.c_str(), shown.c_str())) {
                if (ImGui::Selectable(trLabel("(none)"), param.stringVal.empty())) choose("");
                for (const auto* other : Animator::instance()->nodesOf<SceneObjectNode>())
                    if (object->canHangFrom(*other) && ImGui::Selectable(other->getName().c_str(), other->getName() == param.stringVal))
                        choose(other->getName());
                ImGui::EndCombo();
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip.c_str());
            continue;
        }

        // M11 — snapshot de la valeur AVANT le widget (= valeur au début du frame,
        // avant toute mutation). Sert d'« old » pour l'EditParamCommand (undo).
        const auto preEdit = ParamValueSnapshot::of(param);
        // Un réglage conduit par un lien montre la valeur reçue.
        const auto input = node->getInputs().find(param.name);
        const auto sources = input == node->getInputs().end() ? std::vector<AnimationNode*>() : Animator::instance()->getSourceNodes(input->second);
        ImGui::BeginDisabled(!sources.empty());
        // Début et fin de l'édition, lus sur l'élément qui se règle.
        ImGuiID touched = 0;
        bool began = false, ended = false, edited = false;
        const auto look = [&] {
            touched = ImGui::GetItemID();
            began = ImGui::IsItemActivated();
            ended = ImGui::IsItemDeactivated();
            edited = ImGui::IsItemDeactivatedAfterEdit();
        };

        switch (param.type) {
            case ParamType::FLOAT: {
                writeName();
                ImGui::SetNextItemWidth(-1.0f);
                const auto range = openedRange(id, param.floatVal, param.minVal, param.maxVal);
                if (typedOnDoubleClick(id.c_str(), param.floatVal, [&] {
                        return ImGui::SliderFloat(id.c_str(), &param.floatVal, range.first, range.second); })) {
                    if (mIsRecording && mRecordValueCb && node->getInputs().contains(param.name))
                        mRecordValueCb(mSelectedNode, param.name, param.floatVal, mCurrentBeat);
                }
                rangeTip(param, help);
                portMenu(*node, param.name, param.minVal, param.maxVal);
                break;
            }
            case ParamType::INT: {
                writeName();
                ImGui::SetNextItemWidth(-1.0f);
                if (typedOnDoubleClick(id.c_str(), param.intVal, [&] {
                        return ImGui::SliderInt(id.c_str(), &param.intVal, static_cast<int>(param.minVal), static_cast<int>(param.maxVal)); })) {
                    if (mIsRecording && mRecordValueCb && node->getInputs().contains(param.name))
                        mRecordValueCb(mSelectedNode, param.name, static_cast<float>(param.intVal), mCurrentBeat);
                }
                rangeTip(param, help);
                portMenu(*node, param.name, param.minVal, param.maxVal);
                break;
            }
            case ParamType::BOOL: {
                ImGui::Checkbox((label + id).c_str(), &param.boolVal);
                if (!tip.empty() && ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", tip.c_str());
                }
                portMenu(*node, param.name, 0.0f, 1.0f);
                break;
            }
            case ParamType::STRING:
            case ParamType::MESH:
            case ParamType::SHADER: {
                writeName();
                if (param.fileFilter) {
                    fileField(id, param, tip);
                    break;
                }
                ImGui::SetNextItemWidth(-1.0f);
                // v3.5.2 Sprint S6 Lot W: readOnly = true → render as disabled text
                // (used for mirrors target_entity / material_out / texture_out / current_texture).
                if (param.readOnly) {
                    const std::string whole = param.stringVal.empty() ? tr("(empty)") : param.stringVal;
                    const auto fitted = fitText(whole, ImGui::GetContentRegionAvail().x);
                    ImGui::TextDisabled("%s", fitted.c_str());
                    if (fitted != whole && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip.empty() ? whole.c_str() : (whole + "\n" + tip).c_str());
                } else if (param.name == "dest_ip" || param.name == "target_ip" || param.name == "knobs") {
                    typedText(id, param);       // à mi-chemin, une adresse ou un nom de bouton en désigne un autre
                } else {
                    ImGui::InputText(id.c_str(), &param.stringVal);
                }
                if (!tip.empty() && ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", tip.c_str());
                }
                break;
            }
            case ParamType::TEXTURE: {
                writeName();
                const std::string popupId = "TexPicker##" + param.name;
                if (mThumbCache) {
                    ImGui::Image(mThumbCache->getThumbnail(param.stringVal), {20, 20});
                    ImGui::SameLine();
                }
                if (ImGui::Button((fitButton(param.stringVal.empty() ? tr("(none)") : param.stringVal) + "###btn" + param.name).c_str())) {
                    ImGui::OpenPopup(popupId.c_str());
                    mPickerSearch[0] = '\0';
                }
                if (ImGui::BeginPopup(popupId.c_str())) {
                    // L'essai appartient à ce réglage de ce nœud, et à lui seul.
                    if (mPreview.node != mSelectedNode || mPreview.param != param.name) {
                        endPreview();
                        mPreview = {mSelectedNode, param.name, param.stringVal, {}};
                    }
                    const auto take = [&](const std::string& picture) {
                        ParamValueSnapshot before, after;
                        before.type = after.type = param.type;
                        before.s = std::exchange(mPreview, {}).original;
                        after.s = picture;
                        if (before == after) param.stringVal = picture;
                        else CommandManager::instance().execute(std::make_unique<EditParamCommand>(mSelectedNode, param.name, before, after));
                        ImGui::CloseCurrentPopup();
                    };
                    ImGui::InputTextWithHint("##texSearch", tr("Search..."), mPickerSearch, sizeof(mPickerSearch));
                    std::vector<const std::string*> offered;
                    for (const auto& one : ResourceEnumerator::listTextures()) if (containsText(one, mPickerSearch)) offered.push_back(&one);
                    bool tried = false;
                    ImGui::BeginChild("##texGrid", {320, 280});
                    constexpr float kSide = 48.0f, kGap = 4.0f;
                    const int count = static_cast<int>(offered.size());
                    const int perRow = std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + kGap) / (kSide + kGap)));
                    // Seules les vignettes visibles sont lues.
                    ImGuiListClipper rows;
                    if (mThumbCache) rows.Begin((count + perRow - 1) / perRow, kSide + ImGui::GetStyle().ItemSpacing.y);
                    while (mThumbCache && rows.Step())
                        for (int i = rows.DisplayStart * perRow; i < std::min(count, rows.DisplayEnd * perRow); ++i) {
                            const std::string& name = *offered[static_cast<std::size_t>(i)];
                            if (i % perRow > 0) ImGui::SameLine(0.0f, kGap);
                            const ImTextureID thumb = mThumbCache->getThumbnail(name);
                            ImGui::Image(thumb, {kSide, kSide});
                            if (name == mPreview.original)
                                ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), IM_COL32(255, 153, 0, 255), 0.0f, 0, 2.0f);
                            // Une vignette cliquée est choisie : elle n'est plus un essai.
                            if (ImGui::IsItemClicked()) {
                                take(name);
                            } else if (ImGui::IsItemHovered() && !mPreview.node.empty()) {
                                tried = true;
                                if (name != mPreview.shown) param.stringVal = mPreview.shown = name;
                                ImGui::BeginTooltip();
                                ImGui::Image(thumb, {128, 128});
                                ImGui::TextUnformatted(name.c_str());
                                ImGui::EndTooltip();
                            }
                        }
                    if (!tried && !mPreview.shown.empty()) {
                        param.stringVal = mPreview.original;
                        mPreview.shown.clear();
                    }
                    ImGui::EndChild();
                    ImGui::EndPopup();
                } else if (mPreview.node == mSelectedNode && mPreview.param == param.name) {
                    endPreview();       // fermée sans choix : l'image d'avant revient
                }
                break;
            }
            case ParamType::MATERIAL:
            case ParamType::PARTICLE:
            case ParamType::COMPOSITOR: {
                writeName();
                // Sans matière choisie, un objet garde celles de son maillage.
                const char* nothing = param.type != ParamType::MATERIAL ? tr("(none)")
                                    : nodeType == "SceneObjectNode" ? tr("(from the mesh)") : tr("(no material)");
                const auto shownItem = [&](const std::string& item) {
                    return param.type == ParamType::COMPOSITOR ? Language::instance().choiceName("PostProcessNode", item) : item;
                };
                const std::string btnLbl2 = fitButton(param.stringVal.empty() ? nothing : shownItem(param.stringVal));
                std::string popId = "Picker##" + param.name;
                if (ImGui::Button((btnLbl2 + "##btn" + param.name).c_str())) {
                    ImGui::OpenPopup(popId.c_str());
                    mPickerSearch[0] = '\0';
                }
                if (ImGui::BeginPopup(popId.c_str())) {
                    ImGui::InputTextWithHint("##pickSearch", tr("Search..."), mPickerSearch, sizeof(mPickerSearch));
                    const auto& items = param.type == ParamType::MATERIAL ? ResourceEnumerator::listMaterials()
                                      : param.type == ParamType::PARTICLE ? ResourceEnumerator::listParticleTemplates() : ResourceEnumerator::listCompositors();
                    std::string q = mPickerSearch;
                    std::transform(q.begin(), q.end(), q.begin(), ::tolower);
                    ImGui::BeginChild("##pickList", {250, 200});
                    const auto offer = [&](const std::string& item) {
                        if (!q.empty() && !containsText(item, q) && !containsText(shownItem(item), q)) return;
                        if (!ImGui::Selectable(((item.empty() ? nothing : shownItem(item)) + "###" + item).c_str(), item == param.stringVal)) return;
                        ParamValueSnapshot oldS; oldS.type = param.type; oldS.s = param.stringVal;
                        ParamValueSnapshot newS; newS.type = param.type; newS.s = item;
                        CommandManager::instance().execute(std::make_unique<EditParamCommand>(mSelectedNode, param.name, oldS, newS));
                        ImGui::CloseCurrentPopup();
                    };
                    if (param.type == ParamType::MATERIAL) offer({});
                    for (const auto& item : items) offer(item);
                    ImGui::EndChild();
                    ImGui::EndPopup();
                }
                break;
            }
            case ParamType::ENUM: {
                writeName();
                ImGui::SetNextItemWidth(-1.0f);
                if (!param.choices.empty()) {
                    int current = -1;
                    for (int i = 0; i < static_cast<int>(param.choices.size()); i++) {
                        if (param.choices[i] == param.stringVal) { current = i; break; }
                    }
                    // Un choix absent de la liste (appareil débranché, nœud éteint) se lit quand même.
                    const std::string preview = current >= 0 ? Language::instance().choiceName(nodeType, param.choices[current])
                                              : param.stringVal.empty() ? std::string(tr("(none)")) : trWith("{} (missing)", param.stringVal);
                    if (ImGui::BeginCombo(id.c_str(), preview.c_str())) {
                        // Une longue liste (les appareils de lumière, par milliers) se cherche ; elle s'ouvre sur le choix en cours.
                        const bool opening = ImGui::IsWindowAppearing(), many = param.choices.size() > 40;
                        if (opening) mPickerSearch[0] = '\0';
                        if (many) {
                            ImGui::SetNextItemWidth(-1.0f);
                            ImGui::InputTextWithHint("##choiceSearch", tr("Search..."), mPickerSearch, sizeof(mPickerSearch));
                        }
                        std::string words = many ? mPickerSearch : "";
                        std::transform(words.begin(), words.end(), words.begin(), ::tolower);
                        for (int i = 0; i < static_cast<int>(param.choices.size()); i++) {
                            bool selected = (i == current);
                            if (!words.empty() && !containsText(param.choices[i], words) && !containsText(Language::instance().choiceName(nodeType, param.choices[i]), words)) continue;
                            const bool chosen = ImGui::Selectable(Language::instance().choiceLabel(nodeType, param.choices[i]).c_str(), selected);
                            if (selected && opening) ImGui::SetScrollHereY();
                            if (chosen) {
                                ParamValueSnapshot from = preEdit, to = preEdit;
                                to.s = param.choices[i];
                                CommandManager::instance().execute(std::make_unique<EditParamCommand>(
                                    mSelectedNode, param.name, from, to));
                            }
                        }
                        ImGui::EndCombo();
                    }
                }
                if (!tip.empty() && ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", tip.c_str());
                }
                break;
            }
            case ParamType::COLOR: {
                writeName();
                ImGui::SetNextItemWidth(-1.0f);
                ImGui::ColorEdit3(id.c_str(), param.colorVal,
                    ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_DisplayRGB);
                look();       // avant les trois couleurs assorties
                if (!tip.empty() && ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", tip.c_str());
                }
                // Color harmonies display
                {
                    const auto pickColor = [&](float r, float g, float b) {
                        ParamValueSnapshot to = preEdit;
                        to.col[0] = r; to.col[1] = g; to.col[2] = b;
                        CommandManager::instance().execute(std::make_unique<EditParamCommand>(
                            mSelectedNode, param.name, preEdit, to));
                    };
                    float h, s, v;
                    ImGui::ColorConvertRGBtoHSV(param.colorVal[0], param.colorVal[1], param.colorVal[2], h, s, v);
                    // Complementary
                    float ch = std::fmod(h + 0.5f, 1.0f);
                    float cr, cg, cb;
                    ImGui::ColorConvertHSVtoRGB(ch, s, v, cr, cg, cb);
                    ImVec4 comp(cr, cg, cb, 1.0f);
                    // Triadic
                    float t1h = std::fmod(h + 0.333f, 1.0f);
                    float t2h = std::fmod(h + 0.667f, 1.0f);
                    float t1r,t1g,t1b, t2r,t2g,t2b;
                    ImGui::ColorConvertHSVtoRGB(t1h, s, v, t1r, t1g, t1b);
                    ImGui::ColorConvertHSVtoRGB(t2h, s, v, t2r, t2g, t2b);
                    ImVec4 tri1(t1r, t1g, t1b, 1.0f);
                    ImVec4 tri2(t2r, t2g, t2b, 1.0f);

                    ImGui::Text("  ");
                    ImGui::SameLine();
                    ImGui::ColorButton(trLabel("Comp##h"), comp, 0, {16,16});
                    if (ImGui::IsItemClicked()) pickColor(cr, cg, cb);
                    ImGui::SameLine(); ImGui::TextDisabled(tr("Comp"));
                    ImGui::SameLine();
                    ImGui::ColorButton(trLabel("Tri1##h"), tri1, 0, {16,16});
                    if (ImGui::IsItemClicked()) pickColor(t1r, t1g, t1b);
                    ImGui::SameLine();
                    ImGui::ColorButton(trLabel("Tri2##h"), tri2, 0, {16,16});
                    if (ImGui::IsItemClicked()) pickColor(t2r, t2g, t2b);
                    ImGui::SameLine(); ImGui::TextDisabled(tr("Triadic"));
                }
                break;
            }
            case ParamType::VEC3: {
                writeName();
                ImGui::SetNextItemWidth(-1.0f);
                ImGui::DragFloat3(id.c_str(), param.vec3Val, 0.1f);
                if (!tip.empty() && ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", tip.c_str());
                }
                break;
            }
        }

        // Quel que soit son genre, un réglage touché entraîne ses entrées.
        if (ParamValueSnapshot::of(param) != preEdit) node->portsFollow(param);

        // Une édition, une commande : de la valeur d'avant le geste à celle de la fin.
        if (param.type != ParamType::COLOR) look();
        if (began) {
            closeEdit();
            mEdit = {touched, mSelectedNode, param.name, true, sTypingStarted ? ParamValueSnapshot::of(param) : preEdit, 0.0f};
        }
        if (ended && mEdit.setting && mEdit.node == mSelectedNode && mEdit.name == param.name) {
            const Edit edit = std::exchange(mEdit, {});
            if (const auto now = ParamValueSnapshot::of(param); edited && now != edit.from)
                keepEdit(touched, std::make_unique<EditParamCommand>(mSelectedNode, param.name, edit.from, now));
        }
        ImGui::EndDisabled();
        if (!sources.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", trWith("Driven by {}", sources.front()->getName()).c_str());
    }
}

void InspectorPanel::renderFloatPorts() {
    auto* animator = Animator::instance();
    auto* node = animator->getRegisteredNode(mSelectedNode);
    if (!node) return;

    // Une entrée déjà réglée plus haut, par elle-même ou par sa couleur, n'est pas répétée.
    const auto* spec = node->getParamSpec();
    const auto covered = [&](const std::string& name) {
        if (!spec) return false;
        if (spec->getParam(name)) return true;
        const auto dot = name.rfind('.');
        const auto* color = dot == std::string::npos ? nullptr : spec->getParam(name.substr(0, dot));
        return color && color->type == ParamType::COLOR;
    };
    std::vector<std::pair<std::string, AnimationPort*>> shown;
    float labels = 80.0f;
    for (const auto& [name, port] : node->getInputs()) {
        // Les entrées d'horloge et celles qui désignent un nœud ne se règlent pas.
        if (port->isLinkOnly() || name == "dt" || name == "beat" || name == "beatFrac" || covered(name)) continue;
        shown.emplace_back(name, port);
        labels = std::max(labels, ImGui::CalcTextSize(Language::instance().portName(node->getTypeName(), name).c_str()).x + ImGui::GetStyle().WindowPadding.x + ImGui::GetStyle().ItemSpacing.x);
    }
    if (shown.empty()) return;
    labels = std::min(labels, std::max(80.0f, 0.45f * ImGui::GetWindowWidth()));      // la place d'un curseur, même avec un nom très long
    ImGui::TextDisabled(tr("Input Ports"));
    for (const auto& [name, port] : shown) {
        const std::string& portName = name;
        const auto sources = animator->getSourceNodes(port);
        const std::string whole = Language::instance().portName(node->getTypeName(), portName);
        const std::string fitted = fitText(whole, labels - ImGui::GetCursorPosX() - ImGui::GetStyle().ItemSpacing.x);
        ImGui::TextUnformatted(fitted.c_str());
        if (ImGui::IsItemHovered()) {
            std::string tip = Language::instance().portTip(node->getTypeName(), portName, node->getPortTooltip(portName));
            if (fitted != whole) tip = tip.empty() ? whole : whole + "\n" + tip;
            if (!sources.empty()) tip += (tip.empty() ? "" : "\n") + trWith("Driven by {}", sources.front()->getName());
            if (!tip.empty()) ImGui::SetTooltip("%s", tip.c_str());
        }
        ImGui::SameLine(labels);
        // Une entrée reliée montre la valeur reçue.
        ImGui::BeginDisabled(!sources.empty());
        if (portName == "enabled") {
            bool on = node->isEnabled();
            if (ImGui::Checkbox("##in_enabled", &on))
                CommandManager::instance().execute(std::make_unique<SetEnabledCommand>(mSelectedNode, !on, on));
            portMenu(*node, portName, 0.0f, 1.0f);
            ImGui::EndDisabled();
            continue;
        }
        const auto [lowest, highest] = node->inputRange(portName);
        // La case du nombre garde sa place, le curseur prend le reste.
        const float number = ImGui::CalcTextSize("-000.0000").x + 2.0f * ImGui::GetStyle().FramePadding.x;
        ImGui::SetNextItemWidth(std::max(30.0f, ImGui::GetContentRegionAvail().x - number - ImGui::GetStyle().ItemSpacing.x));
        portField(portName, *port, [&](float& v) {
            const std::string id = "##in_" + portName;
            if (const auto known = node->knownRange(portName)) {
                const auto range = openedRange(id, v, known->first, known->second);
                return typedOnDoubleClick(id.c_str(), v, [&] { return ImGui::SliderFloat(id.c_str(), &v, range.first, range.second); });
            }
            return ImGui::DragFloat(id.c_str(), &v, std::max(0.01f, std::abs(v) * 0.01f));
        });
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(kHandHint));
        portMenu(*node, portName, lowest, highest);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(number);
        portField(portName, *port, [&](float& v) {
            return ImGui::InputFloat(("##n_" + portName).c_str(), &v, 0.0f, 0.0f, "%.4f");
        });
        ImGui::EndDisabled();
    }
}

void InspectorPanel::giveText(const ParamDef& param, const std::string& text) {
    if (text == param.stringVal) return;
    const auto before = ParamValueSnapshot::of(param);
    auto after = before;
    after.s = text;
    CommandManager::instance().execute(std::make_unique<EditParamCommand>(mSelectedNode, param.name, before, after));
}

/// Un texte qui ne vaut qu'une fois entier. Choisir un autre nœud pendant la saisie la termine (closeEdit).
void InspectorPanel::typedText(const std::string& id, const ParamDef& param) {
    const auto mine = [&] { return mTyped.node == mSelectedNode && mTyped.param == param.name; };
    std::string text = mine() ? mTyped.text : param.stringVal;
    if (ImGui::InputText(id.c_str(), &text)) mTyped = {mSelectedNode, param.name, text};
    if (ImGui::IsItemDeactivatedAfterEdit() && mine()) {
        giveText(param, std::exchange(mTyped, {}).text);
        mEdit = {};         // la commande est écrite : la fin du geste n'en ajoute pas une seconde
    }
}

void InspectorPanel::fileField(const std::string& id, const ParamDef& param, const std::string& tip) {
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 34.0f);
    typedText(id, param);
    if (!tip.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip.c_str());
    ImGui::SameLine();
    if (ImGui::Button(("..." + id).c_str()) && mChooseFileFn)
        if (const auto path = mChooseFileFn(param.fileFilter); !path.empty()) giveText(param, path);
}

void InspectorPanel::portMenu(const AnimationNode& node, const std::string& port, float lowest, float highest) {
    if (!node.getInputs().count(port) || !ImGui::BeginPopupContextItem(("##portMenu_" + port).c_str())) return;
    if (ImGui::MenuItem(trLabel("Add to Timeline")) && mAddToTimelineCb) mAddToTimelineCb(mSelectedNode, port, lowest, highest);
    ImGui::Separator();
    auto& midi = MidiLearnManager::instance();
    const auto aims = [&](const MidiLearnTarget& t) { return t.type == "port" && t.nodeName == mSelectedNode && t.portName == port; };
    if (midi.isLearning() && aims(midi.getLearnTarget())) {
        if (ImGui::MenuItem(trLabel("Cancel MIDI Learn"))) midi.cancelLearn();
    } else if (ImGui::MenuItem(trLabel("MIDI Learn"))) {
        MidiLearnTarget target;
        target.type = "port";
        target.nodeName = mSelectedNode;
        target.portName = port;
        midi.startLearn(target);
    }
    const auto& bindings = midi.getBindings();
    const auto own = std::find_if(bindings.begin(), bindings.end(), [&](const MidiBinding& b) { return aims(b.target); });
    if (own != bindings.end()) {
        ImGui::TextDisabled(tr("MIDI: %s#%d ch%d"), own->midiType.c_str(), own->number, own->channel);
        if (ImGui::MenuItem(trLabel("Clear MIDI Binding"))) midi.removeBinding(static_cast<int>(own - bindings.begin()));
    }
    ImGui::EndPopup();
}

void InspectorPanel::portField(const std::string& portName, AnimationPort& port,
                               const std::function<bool(float&)>& field) {
    const float before = port.getValue();
    float value = before;
    const bool changed = field(value);
    const ImGuiID item = ImGui::GetItemID();
    if (ImGui::IsItemActivated()) {
        closeEdit();
        mEdit = {item, mSelectedNode, portName, false, {}, sTypingStarted ? value : before};
    }
    if (changed) port.setValue(value);
    if (changed && mIsRecording && mRecordValueCb) mRecordValueCb(mSelectedNode, portName, value, mCurrentBeat);
    if (!ImGui::IsItemDeactivated() || mEdit.item != item) return;
    const bool edited = ImGui::IsItemDeactivatedAfterEdit();
    const Edit edit = std::exchange(mEdit, {});
    if (edited && value != edit.value)
        keepEdit(item, std::make_unique<EditPortValueCommand>(mSelectedNode, portName, edit.value, value));
}

void InspectorPanel::renderLuaEditor() {
    auto* animator = Animator::instance();
    auto* node = animator->getRegisteredNode(mSelectedNode);
    if (!node) return;

    // Seulement les nœuds programmés par l'utilisateur, pas ceux du catalogue écrits en Lua.
    auto* luaNode = dynamic_cast<LuaAnimationNode*>(node);
    if (!luaNode || luaNode->getTypeName() != "LuaAnimationNode") return;

    // Chaque nœud garde son brouillon ; sans brouillon, le texte suit le code du nœud.
    if (mSelectedNode != mLuaSourceNode) {
        if (mLuaModified) mLuaDrafts[mLuaSourceNode] = mLuaSource;
        const auto draft = mLuaDrafts.extract(mSelectedNode);
        mLuaModified = !draft.empty();
        mLuaSource = draft.empty() ? std::string(luaNode->getSource()) : draft.mapped();
        mLuaSourceNode = mSelectedNode;
        mLuaError.clear();
    } else if (!mLuaModified && mLuaSource != luaNode->getSource()) {
        mLuaSource = luaNode->getSource();
    }

    if (luaNode->isHeld()) {
        ImGui::PushTextWrapPos();
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, tr("This code was never allowed on this PC and does not run. It could read, change and delete your files."));
        ImGui::PopTextWrapPos();
        if (ImGui::Button(trLabel("Allow this code"))) {
            luaNode->setSource(mLua, std::string(luaNode->getSource()));
            KnownCode::instance().keep();
        }
    }
    ImGui::TextDisabled(tr("Lua Source"));
    if (mLuaModified) {
        ImGui::SameLine();
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, tr("(modified)"));
    }

    // Le texte grandit avec la saisie.
    const auto grow = [](ImGuiInputTextCallbackData* data) {
        auto& text = *static_cast<std::string*>(data->UserData);
        text.resize(data->BufTextLen);
        data->Buf = text.data();
        return 0;
    };
    ImGui::PushID(mSelectedNode.c_str());
    ImGui::InputTextMultiline("##luasrc", mLuaSource.data(), mLuaSource.capacity() + 1, {-1.0f, 120.0f},
                              ImGuiInputTextFlags_CallbackResize, grow, &mLuaSource);
    if (ImGui::IsItemEdited()) mLuaModified = true;
    ImGui::PopID();

    if (ImGui::Button(trLabel("Apply")) && mLuaModified) {
        const auto apply = [this, name = mSelectedNode](const std::string& source) {
            auto* target = dynamic_cast<LuaAnimationNode*>(Animator::instance()->getRegisteredNode(name));
            if (target) mLuaError = target->setSource(mLua, source) ? std::string() : target->getErrorText();
        };
        const auto before = luaNode->getCode();
        apply(mLuaSource);
        if (mLuaError.empty())
            CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Edit code of '{}'", mSelectedNode),
                [apply, source = mLuaSource] { apply(source); }, [this, before, name = mSelectedNode] {
                    if (auto* target = dynamic_cast<LuaAnimationNode*>(Animator::instance()->getRegisteredNode(name))) target->restoreCode(before);
                    mLuaError.clear();
                }));
        mLuaModified = !mLuaError.empty();   // un code refusé reste à l'écran
    }
    if (!mLuaError.empty()) {
        ImGui::TextColored({1, 0, 0, 1}, "%s", mLuaError.c_str());
    }
}


void InspectorPanel::renderRenameDelete() {
    std::string newName = mSelectedNode;
    // L'horloge appartient au programme : les contenus la nomment, et elle ne se retire pas.
    ImGui::BeginDisabled(dynamic_cast<RootTimeNode*>(Animator::instance()->getRegisteredNode(mSelectedNode)) != nullptr);

    const auto& style = ImGui::GetStyle();
    const float after = ImGui::CalcTextSize(tr("Name")).x + ImGui::CalcTextSize(tr("Delete")).x + 2.0f * style.FramePadding.x
                      + style.ItemInnerSpacing.x + style.ItemSpacing.x;
    ImGui::SetNextItemWidth(std::clamp(ImGui::GetContentRegionAvail().x - after, 60.0f, 180.0f));
    if (ImGui::InputText(trLabel("Name##rename"), &newName, ImGuiInputTextFlags_EnterReturnsTrue)) {
        if (Animator::instance()->getRegisteredNode(newName)) {
            if (newName != mSelectedNode)
                ToastSystem::instance().toast(trWith("'{}' already exists", newName), ToastSeverity::Warning);
        } else if (Animator::isInternal(newName)) {
            ToastSystem::instance().toast(trWith("'{}' is not a possible name", newName), ToastSeverity::Warning);
        } else if (!newName.empty()) {
            CommandManager::instance().execute(
                std::make_unique<RenameNodeCommand>(mSelectedNode, newName));
        }
    }

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, {0.6f, 0.0f, 0.0f, 1.0f});
    if (ImGui::Button(trLabel("Delete"))) {
        ImGui::OpenPopup("ConfirmDelete");
    }
    ImGui::PopStyleColor();
    ImGui::EndDisabled();

    if (ImGui::BeginPopupModal(trLabel("ConfirmDelete"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text(tr("Delete node '%s'?"), mSelectedNode.c_str());
        ImGui::Separator();
        if (wideButton(trLabel("Yes"), 80.0f)) {
            mDeleteFn(std::exchange(mSelectedNode, {}));
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (wideButton(trLabel("Cancel"), 80.0f)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

} // namespace bbfx
