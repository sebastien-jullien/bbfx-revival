#pragma once

#include "../bbfx.h"
#include "AnimationNode.h"
#include "ParamSpec.h"

#include <sol/sol.hpp>

#include <string>
#include <utility>
#include <vector>

namespace Ogre { class SceneNode; }

namespace bbfx {

/// Un nœud dont le calcul est une fonction Lua. À part : sol2 est long à compiler, et peu de fichiers en ont besoin.
class LuaAnimationNode : public AnimationNode {
public:
    /// Les fonctions gardées restent attachées à l'état principal de Lua, même données depuis une coroutine.
    LuaAnimationNode(const string& name, sol::main_function update);
    ~LuaAnimationNode() override;
    void addInput(const string& name);
    void addOutput(const string& name);
    void update() override;
    void onLinkChanged() override;
    void setUpdateFunction(sol::main_function fn) { mUpdateHook = std::move(fn); }
    /// Appelée au départ d'une partie rejouée, avec l'instant : une fonction qui compte le temps s'y recale.
    void setRestartFunction(sol::main_function fn) { mRestartHook = std::move(fn); }
    void restartAt(double seconds) override;
    /// Donne au nœud le corps de sa fonction de calcul. En cas de faute, le nœud garde la
    /// fonction qu'il avait, affiche l'erreur, et rend false. Son tout premier code est
    /// conservé même fautif : il reste dans le projet.
    bool setSource(sol::state_view lua, const std::string& body);
    /// Garde un code jamais accepté sur ce PC sans l'exécuter, jusqu'à un accord (`KnownCode`).
    void holdSource(const std::string& body);
    bool isHeld() const { return mHeld; }
    const std::string& getSource() const { return mSource; }
    /// Son code tel qu'il est : le texte, la fonction, retenu ou non. `restoreCode` le rend sans rien autoriser de plus.
    struct Code { std::string source, error; sol::main_function run; bool scripted = false, held = false; };
    Code getCode() const { return {mSource, getErrorText(), mUpdateHook, mScripted, mHeld}; }
    void restoreCode(const Code& code);
    std::string getTypeName() const override { return mTypeName; }
    /// Un nœud du catalogue écrit en Lua (LFONode, type de plugin…) porte son propre type.
    void setTypeName(const std::string& type) { mTypeName = type; }
    /// Vrai pour un nœud créé par un script avec sa fonction : son code n'est connu que de ce
    /// script, un projet ne peut pas le garder.
    bool isScripted() const { return mScripted; }
    void setScripted(bool scripted) { mScripted = scripted; }
    /// Returns the name of the first linked target SceneObjectNode (empty if none).
    const std::string& getTargetNodeName() const { mTargetAsked = true; return mTargetNodeName; }
    /// Returns all linked target node names.
    const std::vector<std::string>& getTargetNodeNames() const { return mTargetNodeNames; }
    /// Resolves first target_entity → SceneObjectNode → OGRE SceneNode (nullptr if unlinked).
    Ogre::SceneNode* getTargetSceneNode() const;
    /// Resolves all target entities → SceneNodes.
    std::vector<Ogre::SceneNode*> getTargetSceneNodes() const;
protected:
    /// Un appel de la fonction de calcul, pour la cible courante. Rend l'erreur, vide si tout va bien.
    virtual std::string runHook();
    sol::main_function mUpdateHook, mRestartHook;
    std::string mSource; // Lua source code (for serialization)
    std::string mTypeName = "LuaAnimationNode";
    bool mScripted = false;
    bool mHeld = false;
    ParamSpec mSpec;
    std::string mTargetNodeName;                // first target (compat)
    mutable bool mTargetAsked = false;          // la fonction a demandé « son » objet pendant ce calcul
    std::vector<std::string> mTargetNodeNames;  // all targets
};

} // namespace bbfx
