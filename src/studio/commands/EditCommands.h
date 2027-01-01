#pragma once

#include "CommandManager.h"
#include "../../core/ParamSpec.h"
#include <functional>
#include <string>

namespace bbfx {

// M11 — snapshot d'une valeur de ParamSpec (toutes les variantes de type).
struct ParamValueSnapshot {
    /// Valeur du moment d'un réglage, et retour à cette valeur.
    static ParamValueSnapshot of(const ParamDef& param);
    void putInto(ParamDef& param) const;
    bool operator==(const ParamValueSnapshot&) const = default;

    ParamType type = ParamType::FLOAT;
    float f = 0.0f; int i = 0; bool b = false;
    std::string s;
    float col[4] = {0, 0, 0, 0};
    float v3[3]  = {0, 0, 0};
};

// M11 — édition undoable d'un paramètre ParamSpec depuis l'Inspector. Capture la
// valeur avant/après et la ré-applique, avec les entrées du même nom.
class EditParamCommand : public Command {
public:
    EditParamCommand(const std::string& nodeName, const std::string& paramName,
                     const ParamValueSnapshot& oldVal, const ParamValueSnapshot& newVal);
    void execute() override;
    void undo() override;
    std::string description() const override;
private:
    std::string mNodeName, mParamName;
    ParamValueSnapshot mOld, mNew;
    void apply(const ParamValueSnapshot& v);
};

class EditPortValueCommand : public Command {
public:
    EditPortValueCommand(const std::string& nodeName, const std::string& portName,
                         float oldValue, float newValue);
    void execute() override;
    void undo() override;
    std::string description() const override;
private:
    std::string mNodeName, mPortName;
    float mOldValue, mNewValue;
    void setPortValue(float val);
};

class SetEnabledCommand : public Command {
public:
    SetEnabledCommand(const std::string& nodeName, bool oldEnabled, bool newEnabled);
    void execute() override;
    void undo() override;
    std::string description() const override;
private:
    std::string mNodeName;
    bool mOldEnabled, mNewEnabled;
    bool mWasShown = false;     // une scène éteinte quitte l'image : l'annulation l'y remet
};

class RenameNodeCommand : public Command {
public:
    RenameNodeCommand(const std::string& oldName, const std::string& newName);
    void execute() override;
    void undo() override;
    std::string description() const override;
    /// Prévenu après chaque changement de nom : tout ce qui désigne le nœud le suit.
    static std::function<void(const std::string& from, const std::string& to)> sFollow;
private:
    static void rename(const std::string& from, const std::string& to);
    std::string mOldName, mNewName;
    std::function<void()> mLooksBack;   // rend aux looks ce qu'ils gardaient d'un ancien nœud du nouveau nom
};

} // namespace bbfx
