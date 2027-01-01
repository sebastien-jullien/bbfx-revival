#include "LinkCommands.h"
#include "../ShownNames.h"
#include "../project/NodeState.h"
#include <algorithm>
#include <sstream>

namespace bbfx {

// ── helpers ──────────────────────────────────────────────────────────────────

static bool linkPorts(const std::string& fromNode, const std::string& fromPort,
                      const std::string& toNode, const std::string& toPort) {
    auto* animator = Animator::instance();
    if (!animator) return false;
    auto* fn = animator->getRegisteredNode(fromNode);
    auto* tn = animator->getRegisteredNode(toNode);
    if (!fn || !tn) return false;
    auto& outs = fn->getOutputs();
    auto& ins = tn->getInputs();
    auto oIt = outs.find(fromPort);
    auto iIt = ins.find(toPort);
    if (oIt == outs.end() || iIt == ins.end()) return false;
    if (fromPort == "entity" && toPort == "entity" && !canShareEntity(*fn, *tn)) return false;
    animator->link(oIt->second, iIt->second);
    // Notify target node so it can rebuild its target list from the DAG
    if (fromPort == "entity" && toPort == "entity") {
        tn->onLinkChanged();
    }
    return true;
}

static bool unlinkPorts(const std::string& fromNode, const std::string& fromPort,
                        const std::string& toNode, const std::string& toPort) {
    auto* animator = Animator::instance();
    if (!animator) return false;
    auto* fn = animator->getRegisteredNode(fromNode);
    auto* tn = animator->getRegisteredNode(toNode);
    if (!fn || !tn) return false;
    auto& outs = fn->getOutputs();
    auto& ins = tn->getInputs();
    auto oIt = outs.find(fromPort);
    auto iIt = ins.find(toPort);
    if (oIt == outs.end() || iIt == ins.end()) return false;
    animator->unlink(oIt->second, iIt->second);
    // Notify target node so it can rebuild its target list from the DAG
    if (fromPort == "entity" && toPort == "entity") {
        tn->onLinkChanged();
    }
    return true;
}

// ── CreateLinkCommand ────────────────────────────────────────────────────────

CreateLinkCommand::CreateLinkCommand(const std::string& fromNode,
                                     const std::string& fromPort,
                                     const std::string& toNode,
                                     const std::string& toPort)
    : mFromNode(fromNode), mFromPort(fromPort),
      mToNode(toNode), mToPort(toPort) {}

void CreateLinkCommand::execute() {
    // Une entrée de valeur ne suit qu'un lien : le nouveau prend la place de l'ancien, que l'annulation rend.
    mReplaced.clear();
    mHeld.reset();
    const auto links = Animator::instance() ? Animator::instance()->getLinks() : std::vector<Animator::LinkInfo>{};
    mAlready = std::any_of(links.begin(), links.end(), [this](const auto& l) {
        return l.fromNode == mFromNode && l.fromPort == mFromPort && l.toNode == mToNode && l.toPort == mToPort;
    });
    if (const auto* input = findInput({mToNode, mToPort}); input && mToPort != "entity" && !input->isMultiLink()) {
        for (const auto& link : links)
            if (link.toNode == mToNode && link.toPort == mToPort && (link.fromNode != mFromNode || link.fromPort != mFromPort))
                mReplaced.push_back({link.fromNode, link.fromPort});
        if (!mAlready && mReplaced.empty()) mHeld = input->getValue();
    }
    for (const auto& from : mReplaced) unlinkPorts(from.node, from.port, mToNode, mToPort);
    linkPorts(mFromNode, mFromPort, mToNode, mToPort);

    // Auto-create entity→entity link when connecting data ports between
    // a SceneObjectNode (entity output) and a node with entity input
    // (pas pour un port de référence comme `mesh_source`, qui dit déjà ce qu'il lit).
    const auto* target = Animator::instance() ? Animator::instance()->getRegisteredNode(mToNode) : nullptr;
    const bool reference = target && target->getInputs().count(mToPort) && target->getInputs().at(mToPort)->isMultiLink();
    if (mFromPort != "entity" && mToPort != "entity" && !reference && !mAutoEntityCreated) {
        auto* animator = Animator::instance();
        if (animator) {
            auto* fn = animator->getRegisteredNode(mFromNode);
            auto* tn = animator->getRegisteredNode(mToNode);
            if (fn && tn) {
                // Determine which node is the SceneObjectNode (entity output)
                // and which has the entity input
                std::string sceneNode, targetNode;
                if (tn->getOutputs().count("entity") && fn->getInputs().count("entity"))
                    { sceneNode = mToNode; targetNode = mFromNode; }
                else if (fn->getOutputs().count("entity") && tn->getInputs().count("entity"))
                    { sceneNode = mFromNode; targetNode = mToNode; }

                if (!sceneNode.empty()) {
                    // Check no entity link already exists between these two
                    bool exists = false;
                    for (auto& lk : animator->getLinks()) {
                        if (lk.fromNode == sceneNode && lk.fromPort == "entity" &&
                            lk.toNode == targetNode && lk.toPort == "entity") {
                            exists = true; break;
                        }
                    }
                    if (!exists) {
                        linkPorts(sceneNode, "entity", targetNode, "entity");
                        mAutoEntityFrom = sceneNode;
                        mAutoEntityTo = targetNode;
                        mAutoEntityCreated = true;
                    }
                }
            }
        }
    }
}

void CreateLinkCommand::undo() {
    if (!mAlready) unlinkPorts(mFromNode, mFromPort, mToNode, mToPort);
    if (mHeld)
        if (auto* input = findInput({mToNode, mToPort})) input->setValue(*mHeld);       // le réglage suit au calcul suivant
    for (const auto& from : mReplaced) linkPorts(from.node, from.port, mToNode, mToPort);
    if (mAutoEntityCreated) {
        unlinkPorts(mAutoEntityFrom, "entity", mAutoEntityTo, "entity");
        mAutoEntityCreated = false;
    }
}

std::string CreateLinkCommand::description() const {
    return trWith("Link {}.{} -> {}.{}", mFromNode, shownPort(mFromNode, mFromPort), mToNode, shownPort(mToNode, mToPort));
}

// ── DeleteLinkCommand ────────────────────────────────────────────────────────

DeleteLinkCommand::DeleteLinkCommand(const std::string& fromNode,
                                     const std::string& fromPort,
                                     const std::string& toNode,
                                     const std::string& toPort)
    : mFromNode(fromNode), mFromPort(fromPort),
      mToNode(toNode), mToPort(toPort) {}

void DeleteLinkCommand::execute() {
    mOver.clear();
    if (mFromPort == "entity" && mToPort == "entity") mOver = wornOver(mFromNode, mToNode);
    unlinkPorts(mFromNode, mFromPort, mToNode, mToPort);
}

void DeleteLinkCommand::undo() {
    linkPorts(mFromNode, mFromPort, mToNode, mToPort);
    wearAgain(mFromNode, mOver);
}

std::string DeleteLinkCommand::description() const {
    return trWith("Delete link {}.{} -> {}.{}", mFromNode, shownPort(mFromNode, mFromPort), mToNode, shownPort(mToNode, mToPort));
}

void orderEffects(const std::string& object, const std::vector<std::string>& wanted) {
    std::vector<std::string> before;
    for (const auto& link : Animator::instance()->getLinks())
        if (link.fromNode == object && link.fromPort == "entity" && link.toPort == "entity") before.push_back(link.toNode);
    if (!std::is_permutation(before.begin(), before.end(), wanted.begin(), wanted.end()) || before == wanted) return;
    // Le dernier relié l'emporte : chaque lien est refait à son tour.
    const auto relink = [object](const std::vector<std::string>& order) {
        for (const auto& effect : order) {
            DeleteLinkCommand(object, "entity", effect, "entity").execute();
            CreateLinkCommand(object, "entity", effect, "entity").execute();
        }
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Reorder the effects"),
        [relink, wanted] { relink(wanted); }, [relink, before] { relink(before); }));
}

} // namespace bbfx
