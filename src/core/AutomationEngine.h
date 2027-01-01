#pragma once

#include <map>
#include <string>
#include <utility>

namespace bbfx {

class AutomationData;
class Animator;

class AutomationEngine {
public:
    explicit AutomationEngine(AutomationData* data);

    /// Evaluate all non-muted lanes and inject interpolated values into DAG ports. `onlyChanges` : seulement les valeurs
    /// qui ont changé depuis la dernière fois. En pause, une piste retouchée se voit ainsi, et un réglage fait à la main reste.
    void evaluate(float currentBeat, Animator* animator, bool onlyChanges = false);
    /// Un autre projet s'ouvre : ses pistes ne se comparent pas à celles d'avant.
    void forget() { mGiven.clear(); mStarted = false; }

    void setEnabled(bool enabled) { mEnabled = enabled; }
    bool isEnabled() const { return mEnabled; }

private:
    AutomationData* mData;
    bool mEnabled = true;
    std::map<std::pair<std::string, std::string>, float> mGiven;    // dernière valeur donnée, par nœud et entrée
    bool mStarted = false;
};

} // namespace bbfx
