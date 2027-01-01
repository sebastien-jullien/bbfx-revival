#include "MidiActivityPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../midi/MidiMessage.h"
#include <imgui.h>
#include <cstdio>

namespace bbfx {

static const char* sNoteNames[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

std::string MidiActivityPanel::noteName(int n) {
    if (n < 0 || n > 127) return "?";
    int octave = (n / 12) - 1;
    return std::string(sNoteNames[n % 12]) + std::to_string(octave);
}

std::string MidiActivityPanel::typeName(uint8_t type) {
    switch (type) {
        case MidiMessage::NoteOn:       return "NoteOn";
        case MidiMessage::NoteOff:      return "NoteOff";
        case MidiMessage::ControlChange: return "CC";
        case MidiMessage::ProgramChange: return "PC";
        case MidiMessage::PitchBend:    return "PitchBend";
        case MidiMessage::ChannelAftertouch: return "AfterT";
        case MidiMessage::PolyAftertouch: return "PolyAT";
        case MidiMessage::Start:        return "Start";
        case MidiMessage::Continue:     return "Continue";
        case MidiMessage::Stop:         return "Stop";
        case MidiMessage::SongPosition: return "Position";
        default: return "???";
    }
}

void MidiActivityPanel::render() {
    ImGui::Begin(trLabel("MIDI Activity"));

    auto* mgr = MidiDeviceManager::instance();
    if (!mgr) {
        ImGui::TextDisabled(tr("MIDI not available"));
        ImGui::End();
        return;
    }

    const auto& msgs = mgr->messages();
    float dt = ImGui::GetIO().DeltaTime;
    mMpsTimer += dt;
    mMpsCounter += static_cast<int>(msgs.size());
    if (mMpsTimer >= 1.0f) {
        mMessagesPerSecond = static_cast<float>(mMpsCounter) / mMpsTimer;
        mMpsCounter = 0;
        mMpsTimer = 0.0f;
    }

    for (const auto& m : msgs) {
        if (m.type() == MidiMessage::Clock) continue;   // 24 par battement : comptés, pas listés
        if (mFilterDevice >= 0 && m.deviceId != mFilterDevice) continue;
        if (mFilterChannel > 0 && m.channel() != mFilterChannel) continue;

        LogEntry entry;
        entry.timestamp = m.timestamp;
        entry.deviceId = m.deviceId;
        entry.channel = m.channel();
        entry.type = m.type();
        entry.data1 = m.data1;
        entry.data2 = m.data2;

        // Decode
        if (entry.type == MidiMessage::NoteOn || entry.type == MidiMessage::NoteOff) {
            entry.decoded = noteName(m.data1) + " vel=" + std::to_string(m.data2);
        } else if (entry.type == MidiMessage::ControlChange) {
            entry.decoded = "CC#" + std::to_string(m.data1) + "=" + std::to_string(m.data2);
        } else if (entry.type == MidiMessage::ProgramChange) {
            entry.decoded = "PC#" + std::to_string(m.data1);
        } else if (entry.type == MidiMessage::PitchBend) {
            int bend = (m.data2 << 7) | m.data1;
            entry.decoded = "Bend=" + std::to_string(bend - 8192);
        } else if (entry.type == MidiMessage::SongPosition) {
            entry.decoded = std::to_string((m.data2 << 7) | m.data1);
        } else if (entry.type == MidiMessage::PolyAftertouch) {
            entry.decoded = noteName(m.data1) + " =" + std::to_string(m.data2);
        } else if (entry.type == MidiMessage::ChannelAftertouch) {
            entry.decoded = "=" + std::to_string(m.data1);
        }

        mLog.push_back(entry);
        mMessageCount++;
        if (mLog.size() > kMaxEntries) mLog.pop_front();
    }

    // Stats
    ImGui::Text(tr("Messages: %d | Rate: %.0f/s"), mMessageCount, mMessagesPerSecond);
    ImGui::SameLine();
    if (ImGui::SmallButton(trLabel("Clear"))) { mLog.clear(); mMessageCount = 0; }

    // Filters
    ImGui::SetNextItemWidth(wideEnough("16", 0.0f) + 2.0f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x));
    ImGui::InputInt(trLabel("Ch Filter"), &mFilterChannel);
    if (mFilterChannel < 0) mFilterChannel = 0;
    if (mFilterChannel > 16) mFilterChannel = 16;
    ImGui::SameLine();
    ImGui::SetNextItemWidth(wideEnough("16", 0.0f) + 2.0f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x));
    ImGui::InputInt(trLabel("Dev Filter"), &mFilterDevice);
    if (mFilterDevice < -1) mFilterDevice = -1;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("-1 = all devices"));

    // N11 — case Auto-scroll (avant : `mAutoScroll` hardcodé true, sans contrôle UI).
    ImGui::SameLine();
    ImGui::Checkbox(trLabel("Auto-scroll"), &mAutoScroll);

    ImGui::Separator();

    // Message log
    ImGui::BeginChild("##midilog", {0, 0}, false, ImGuiWindowFlags_HorizontalScrollbar);
    for (auto& e : mLog) {
        // Color by type
        ImVec4 col = {0.8f, 0.8f, 0.8f, 1.0f};
        if (e.type == MidiMessage::NoteOn || e.type == MidiMessage::NoteOff)
            col = {0.3f, 1.0f, 0.3f, 1.0f}; // green
        else if (e.type == MidiMessage::ControlChange)
            col = {0.3f, 0.6f, 1.0f, 1.0f}; // blue
        else if (e.type == MidiMessage::ProgramChange)
            col = {1.0f, 0.8f, 0.2f, 1.0f}; // yellow

        const std::string channel = e.channel > 0 ? "Ch" + std::to_string(e.channel) + " " : "";
        const std::string device = e.deviceId >= 0 ? mgr->getInputDeviceName(e.deviceId) + "  " : "";       // vide : message injecté
        ImGui::TextColored(col, "%s%s%s %s", device.c_str(), channel.c_str(), typeName(e.type).c_str(), e.decoded.c_str());
    }
    if (mAutoScroll && !mLog.empty()) ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();

    ImGui::End();
}

} // namespace bbfx
