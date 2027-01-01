#pragma once

#include <string>
#include <fstream>
#include <atomic>
#include <map>
#include <set>

namespace bbfx {

/// Records input events (key, axis, beat) with timestamps to a .bbfx-session file.
/// Format: JSON Lines (one JSON object per line), flushed after each event.
class InputRecorder {
public:
    InputRecorder() = default;
    ~InputRecorder();

    void start(const std::string& filename);
    void stop();
    bool isRecording() const { return mRecording.load(); }

    void advanceTime(float dt) { mTime += dt; }
    /// Les prises en cours : InputManager leur donne chaque geste.
    static const std::set<InputRecorder*>& recording() { return sRecording; }
    static bool isAnyRecording() { return !sRecording.empty(); }

    void recordKey(int code, const std::string& state);   // "press"/"release"
    /// Un tremblement de moins d'un centième de la course n'est pas un geste.
    void recordAxis(int axis, float value);
    void recordButton(int button, const std::string& state);
    /// Touche qui conduit l'enregistrement lui-même : elle n'entre pas dans la prise.
    void ignore(int code) { mIgnored.insert(code); }
    void recordBeat();

    // v3.2 Studio events
    void recordChordActivate(const std::string& name);
    void recordChordDeactivate(const std::string& name);
    void recordFaderChange(int index, const std::string& node, const std::string& port, float value);
    void recordBPMChange(float bpm);
    void recordPresetInstantiate(const std::string& presetName);

private:
    std::ofstream mFile;
    std::atomic<bool> mRecording{false};
    float mTime = 0.0f;
    std::set<int> mIgnored;
    std::map<int, float> mAxes;
    static std::set<InputRecorder*> sRecording;
};

} // namespace bbfx
