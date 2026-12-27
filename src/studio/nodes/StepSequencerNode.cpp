#include "StepSequencerNode.h"
#include "../../core/PrimitiveNodes.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

StepSequencerNode::StepSequencerNode(const std::string& name) : AnimationNode(name) {
    const auto choice = [this](const char* id, const char* label, std::string value, std::vector<std::string> choices, const char* tip) {
        ParamDef d;
        d.name = id; d.label = label; d.type = ParamType::ENUM;
        d.stringVal = std::move(value); d.choices = std::move(choices); d.tooltip = tip;
        mSpec.addParam(d);
    };
    choice("pattern", "Pattern", "A", patternNames(), "Pattern played now. A section of the score can choose it.");
    choice("steps", "Steps", "16", {"16", "32"}, "16 steps last one bar, 32 steps two bars.");
    const auto slider = [this](const std::string& id, const std::string& label, float value, float min, float max, const char* tip) {
        ParamDef d;
        d.name = id; d.label = label; d.type = ParamType::FLOAT;
        d.floatVal = value; d.minVal = min; d.maxVal = max; d.tooltip = tip;
        mSpec.addParam(d);
    };
    slider("swing", "Swing", 0.0f, 0.0f, 1.0f, "Delays every other step. 0: straight, 0.67: triplet feel, 1: dotted.");
    for (int i = 1; i <= kTracks; ++i) {
        const auto n = std::to_string(i);
        slider("attack_" + n, "Attack " + n, 0.0f, 0.0f, 1.0f, "Seconds this track takes to rise.");
        slider("release_" + n, "Release " + n, 0.2f, 0.01f, 4.0f, "Seconds this track takes to fall back.");
    }
    for (const auto& pattern : patternNames()) {
        ParamDef d;
        d.name = "grid_" + pattern; d.type = ParamType::STRING;
        d.hidden = true;        // la grille s'édite dans son propre tableau
        mSpec.addParam(d);
    }
    setParamSpec(&mSpec);

    addInput(new AnimationPort("beat", -1.0f));
    setPortTooltip("beat", "Beat to play. Without a link, the project's clock.");
    addOutput(new AnimationPort("step"));
    setPortTooltip("step", "Step played now, starting at 1.");
    for (int i = 1; i <= kTracks; ++i) {
        addOutput(new AnimationPort("track_" + std::to_string(i)));
        setPortTooltip("track_" + std::to_string(i), "Force of the last step of this track, 0 to 1, with its attack and release.");
    }
}

const std::vector<std::string>& StepSequencerNode::patternNames() {
    static const std::vector<std::string> names = {"A", "B", "C", "D", "E", "F", "G", "H"};
    return names;
}

std::string StepSequencerNode::getPattern() const { return mSpec.getParam("pattern")->stringVal; }

void StepSequencerNode::setPattern(const std::string& name) {
    const auto& names = patternNames();
    if (std::find(names.begin(), names.end(), name) != names.end()) mSpec.getParam("pattern")->stringVal = name;
}

int StepSequencerNode::getSteps() const { return mSpec.getParam("steps")->stringVal == "32" ? 32 : 16; }

const StepSequencerNode::Grid& StepSequencerNode::grid(const std::string& pattern) const {
    static const Grid empty{};
    const auto* param = mSpec.getParam("grid_" + pattern);
    if (!param) return empty;
    auto& parsed = mParsed[pattern];
    if (parsed.text == param->stringVal) return parsed.grid;
    parsed.text = param->stringVal;
    parsed.grid = {};
    int track = 0, step = 0;
    for (const char c : parsed.text) {
        if (c == '/' || c == '\n') {       // une piste par ligne ; une ligne vide ne compte pas
            if (c == '/' || step > 0) ++track;
            step = 0;
            continue;
        }
        if (c == ' ' || c == '\r') continue;     // les espaces aident à lire
        if (track < kTracks && step < kMaxSteps) parsed.grid[track][step] = c >= '0' && c <= '9' ? c - '0' : c == 'x' || c == 'X' ? 9 : 0;
        ++step;
    }
    return parsed.grid;
}

int StepSequencerNode::getStep(const std::string& pattern, int track, int step) const {
    return track >= 0 && track < kTracks && step >= 0 && step < kMaxSteps ? grid(pattern)[track][step] : 0;
}

void StepSequencerNode::setStep(const std::string& pattern, int track, int step, int force) {
    if (track < 0 || track >= kTracks || step < 0 || step >= kMaxSteps) return;
    auto cells = grid(pattern);
    cells[track][step] = std::clamp(force, 0, 9);
    std::string text;
    int used = 0;
    for (int t = 0; t < kTracks; ++t)
        if (std::any_of(cells[t].begin(), cells[t].end(), [](int f) { return f > 0; })) used = t + 1;
    for (int t = 0; t < used; ++t) {
        if (t) text += '/';
        // 32 pas ne s'écrivent que si la seconde moitié sert.
        const bool full = std::any_of(cells[t].begin() + 16, cells[t].end(), [](int f) { return f > 0; });
        for (int s = 0; s < (full ? kMaxSteps : 16); ++s) text += cells[t][s] ? static_cast<char>('0' + cells[t][s]) : '.';
    }
    setText(pattern, text);
}

std::string StepSequencerNode::getText(const std::string& pattern) const {
    const auto* param = mSpec.getParam("grid_" + pattern);
    return param ? param->stringVal : "";
}

void StepSequencerNode::setText(const std::string& pattern, const std::string& text) {
    if (auto* param = mSpec.getParam("grid_" + pattern)) param->stringVal = text;
}

double StepSequencerNode::stepBeat(long long step, double swing) const {
    return (static_cast<double>(step) + (step % 2 ? swing * 0.5 : 0.0)) / kStepsPerBeat;
}

void StepSequencerNode::update() {
    const auto* time = RootTimeNode::instance();
    const float wanted = mInputs.at("beat")->getValue();
    const double beat = wanted >= 0.0f ? wanted : time ? time->getExactBeat() : 0.0;
    const double secondsPerBeat = 60.0 / (time ? time->getBPM() : 120.0f);
    const double swing = mSpec.getParam("swing")->floatVal;
    const int steps = getSteps();
    const Grid& cells = grid(getPattern());

    // Le dernier pas entamé ; un pas décalé attend son moment.
    auto current = static_cast<long long>(std::floor(beat * kStepsPerBeat));
    while (current >= 0 && stepBeat(current, swing) > beat + 1e-9) --current;
    mPlayed = current >= 0 ? static_cast<int>(current % steps) : -1;
    mOutputs.at("step")->setValue(static_cast<float>(mPlayed + 1));

    for (int t = 0; t < kTracks; ++t) {
        const auto n = std::to_string(t + 1);
        const double attack = mSpec.getParam("attack_" + n)->floatVal, release = std::max(0.01f, mSpec.getParam("release_" + n)->floatVal);
        // Les coups d'un même tour s'ajoutent sans se couper : le plus fort l'emporte.
        double level = 0.0;
        for (int back = 0; back < steps && current - back >= 0; ++back) {
            const auto step = current - back;
            const int force = cells[t][static_cast<std::size_t>(step % steps)];
            if (!force) continue;
            const double since = (beat - stepBeat(step, swing)) * secondsPerBeat;
            const double height = since < attack ? since / attack : std::max(0.0, 1.0 - (since - attack) / release);
            level = std::max(level, force / 9.0 * height);
            if (since > attack + release) break;
        }
        mOutputs.at("track_" + n)->setValue(static_cast<float>(level));
    }
}

} // namespace bbfx
