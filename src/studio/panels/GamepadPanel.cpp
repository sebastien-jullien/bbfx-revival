#include "GamepadPanel.h"
#include "../assistant/Pointer.h"
#include "PanelText.h"
#include "../../core/Language.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include <SDL3/SDL.h>
#include <imgui.h>

#include "../../input/GamepadManager.h"
#include "../../input/GamepadMappingProfile.h"
#include "../../input/InputManager.h"
#include "../ToastSystem.h"
#include "../LearnBindingManager.h"

namespace bbfx {

namespace {

constexpr int    kStickButtonCount = 15;  // SDL3 face+dpad+shoulder+stick+start/back
constexpr float  kDeadzone         = 0.15f;

const char* buttonName(int b) {
    static const char* kNames[] = {
        "A", "B", "X", "Y",
        trLater("Back"), "Guide", "Start",
        "L3", "R3", "L1", "R1",
        trLater("Up"), trLater("Down"), trLater("Left"), trLater("Right"),
    };
    if (b >= 0 && b < IM_ARRAYSIZE(kNames)) return tr(kNames[b]);
    return "?";
}

const char* powerText(GamepadManager::PowerState state) {
    switch (state) {
        case GamepadManager::PowerState::OnBattery: return tr("on battery");
        case GamepadManager::PowerState::NoBattery: return tr("no battery");
        case GamepadManager::PowerState::Charging:  return tr("charging");
        case GamepadManager::PowerState::Charged:   return tr("charged");
        default:                                    return tr("battery level unknown");
    }
}

ImU32 batteryColor(int pct) {
    if (pct < 0)      return IM_COL32(120, 120, 120, 255);
    if (pct < 20)     return IM_COL32(230,  60,  60, 255);
    if (pct < 50)     return IM_COL32(240, 160,  40, 255);
    return IM_COL32(60, 200, 90, 255);
}

GamepadManager& gp() {
    return InputManager::instance()->getJoystick();
}

float axisDeadzone(float v) {
    return (std::fabs(v) < kDeadzone) ? 0.0f : v;
}

void drawStick(ImDrawList* dl, ImVec2 center, float radius,
               float x, float y, const char* label) {
    dl->AddCircle(center, radius, IM_COL32(100, 100, 110, 255), 48, 2.0f);
    // Deadzone circle
    dl->AddCircle(center, radius * kDeadzone, IM_COL32(60, 60, 70, 255), 24, 1.0f);
    // Point
    ImVec2 p{ center.x + x * radius, center.y + y * radius };
    dl->AddCircleFilled(p, 6.0f, IM_COL32(100, 200, 255, 255), 16);
    dl->AddLine(center, p, IM_COL32(100, 200, 255, 180), 1.5f);
    // Label
    ImVec2 ts = ImGui::CalcTextSize(label);
    dl->AddText({ center.x - ts.x * 0.5f, center.y - radius - ts.y - 2 },
                IM_COL32(220, 220, 220, 255), label);
}

void drawTrigger(ImDrawList* dl, ImVec2 topLeft, ImVec2 size,
                 float value, const char* label) {
    value = std::clamp(value, 0.0f, 1.0f);
    dl->AddRect(topLeft, { topLeft.x + size.x, topLeft.y + size.y },
                IM_COL32(100, 100, 110, 255), 2.0f, 0, 1.5f);
    float h = size.y * value;
    dl->AddRectFilled({ topLeft.x + 2, topLeft.y + size.y - h },
                      { topLeft.x + size.x - 2, topLeft.y + size.y - 2 },
                      IM_COL32(255, 180, 60, 220), 1.5f);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%s %3d%%", label, int(value * 100.0f));
    dl->AddText({ topLeft.x, topLeft.y + size.y + 2 },
                IM_COL32(220, 220, 220, 255), buf);
}

// Project an XYZ point to 2D with tiny orthographic projection for the
// rotating cube preview. Rotation matrix applied is RzRyRx.
void project(float x, float y, float z,
             float ax, float ay, float az,
             ImVec2 center, float scale,
             ImVec2& out) {
    auto toRad = [](float d) { return d * 3.14159265f / 180.0f; };
    float cx = std::cos(toRad(ax)), sx = std::sin(toRad(ax));
    float cy = std::cos(toRad(ay)), sy = std::sin(toRad(ay));
    float cz = std::cos(toRad(az)), sz = std::sin(toRad(az));
    // Rx
    float y1 = cx * y - sx * z;
    float z1 = sx * y + cx * z;
    // Ry
    float x2 = cy * x + sy * z1;
    float z2 = -sy * x + cy * z1;
    // Rz
    float x3 = cz * x2 - sz * y1;
    float y3 = sz * x2 + cz * y1;
    // Orthographic projection (ignore z2, add slight perspective for depth)
    float s = scale / (1.0f + z2 * 0.002f);
    out.x = center.x + x3 * s;
    out.y = center.y + y3 * s;
}

void drawGyroCube(ImDrawList* dl, ImVec2 center, float size,
                  float ax, float ay, float az) {
    float s = size * 0.5f;
    const float verts[8][3] = {
        {-s,-s,-s},{ s,-s,-s},{ s, s,-s},{-s, s,-s},
        {-s,-s, s},{ s,-s, s},{ s, s, s},{-s, s, s},
    };
    ImVec2 p[8];
    for (int i = 0; i < 8; ++i) {
        project(verts[i][0], verts[i][1], verts[i][2],
                ax, ay, az, center, 1.0f, p[i]);
    }
    static const int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},
        {4,5},{5,6},{6,7},{7,4},
        {0,4},{1,5},{2,6},{3,7},
    };
    for (auto& e : edges) {
        dl->AddLine(p[e[0]], p[e[1]], IM_COL32(120, 200, 255, 255), 1.5f);
    }
    // Draw local axes
    ImVec2 o, xx, yy, zz;
    project(0, 0, 0, ax, ay, az, center, 1.0f, o);
    project(size * 0.7f, 0, 0, ax, ay, az, center, 1.0f, xx);
    project(0, size * 0.7f, 0, ax, ay, az, center, 1.0f, yy);
    project(0, 0, size * 0.7f, ax, ay, az, center, 1.0f, zz);
    dl->AddLine(o, xx, IM_COL32(240,  80,  80, 255), 2.0f);
    dl->AddLine(o, yy, IM_COL32( 80, 240,  80, 255), 2.0f);
    dl->AddLine(o, zz, IM_COL32( 80,  80, 240, 255), 2.0f);
}

} // anonymous

GamepadPanel::GamepadPanel() {
    // mLastUpdateSec already initialized to 0.0 in the header;
    // ImGui::GetTime() is not safe here (context may not exist yet).
}

GamepadPanel::~GamepadPanel() = default;

void GamepadPanel::render(bool* open) {
    if (!open || !*open) return;

    if (!ImGui::Begin(trLabel("Gamepad##gp_panel"), open)) {
        ImGui::End();
        return;
    }

    GamepadManager& g = gp();
    int count = g.getCount();
    if (count == 0) {
        ImGui::TextDisabled(tr("No gamepad detected. Plug in a controller and try again."));
        ImGui::End();
        return;
    }

    if (mIndex >= count) mIndex = 0;

    double now = ImGui::GetTime();
    double dt  = std::clamp(now - mLastUpdateSec, 0.0, 0.1);      // panneau rouvert : le temps passé fermé ne compte pas
    mLastUpdateSec = now;

    // Device selector
    if (count > 1) {
        std::vector<std::string> names;
        names.reserve(count);
        for (int i = 0; i < count; ++i) names.emplace_back(g.getName(i));
        std::vector<const char*> ptrs;
        ptrs.reserve(names.size());
        for (auto& n : names) ptrs.push_back(n.c_str());
        ImGui::SetNextItemWidth(320);
        ImGui::Combo(trLabel("Gamepad"), &mIndex, ptrs.data(), static_cast<int>(ptrs.size()));
    }

    renderHeader(g);
    ImGui::Separator();
    renderSticks(g);
    renderTriggers(g);
    renderButtons(g);
    ImGui::Separator();
    renderGyroSphere(g, dt);
    renderTouchpad(g);
    ImGui::Separator();
    renderLED(g, now);
    renderTestButtons(g, now);
    renderCalibration(g, now);
    renderPresets();
    ImGui::Separator();
    renderNames(g);

    ImGui::End();
}

void GamepadPanel::renderHeader(GamepadManager& g) {
    const auto type = g.getType(mIndex);
    ImGui::Text("%s  -  %s", g.getName(mIndex).c_str(), type == GamepadManager::Type::Generic ? tr("Generic") : GamepadManager::typeName(type));

    // La batterie, au bout de la ligne : la barre n'est là que si la manette dit où elle en est.
    const int charge = g.getBatteryPercent(mIndex);
    std::string said = powerText(g.getBatteryState(mIndex));
    if (charge >= 0) said = std::to_string(charge) + "%  " + said;
    const ImVec2 bar{charge >= 0 ? 120.0f : 0.0f, ImGui::GetTextLineHeight()};
    const float gap = charge >= 0 ? ImGui::GetStyle().ItemSpacing.x : 0.0f;
    ImGui::SameLine();
    const float place = ImGui::GetContentRegionMax().x - bar.x - gap - ImGui::CalcTextSize(said.c_str()).x;
    if (place > ImGui::GetCursorPosX()) ImGui::SetCursorPosX(place);
    else ImGui::NewLine();
    if (charge >= 0) {
        const ImVec2 at = ImGui::GetCursorScreenPos();
        auto* drawn = ImGui::GetWindowDrawList();
        drawn->AddRect(at, {at.x + bar.x, at.y + bar.y}, IM_COL32(120, 120, 120, 255), 2.0f, 0, 1.0f);
        drawn->AddRectFilled({at.x + 2, at.y + 2}, {at.x + 2 + (bar.x - 4) * static_cast<float>(charge) / 100.0f, at.y + bar.y - 2}, batteryColor(charge), 1.0f);
        ImGui::Dummy(bar);
        ImGui::SameLine();
    }
    ImGui::TextUnformatted(said.c_str());
}

void GamepadPanel::renderSticks(GamepadManager& g) {
    ImGui::Text(tr("Sticks"));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float radius = 60.0f;
    float spacing = 50.0f;

    float lx = axisDeadzone(g.getAxisValue(mIndex, SDL_GAMEPAD_AXIS_LEFTX));
    float ly = axisDeadzone(g.getAxisValue(mIndex, SDL_GAMEPAD_AXIS_LEFTY));
    float rx = axisDeadzone(g.getAxisValue(mIndex, SDL_GAMEPAD_AXIS_RIGHTX));
    float ry = axisDeadzone(g.getAxisValue(mIndex, SDL_GAMEPAD_AXIS_RIGHTY));

    ImVec2 cL{ p.x + radius + 10,                  p.y + radius + 18 };
    ImVec2 cR{ p.x + radius * 3 + spacing + 10,    p.y + radius + 18 };
    drawStick(dl, cL, radius, lx, ly, tr("Left"));
    drawStick(dl, cR, radius, rx, ry, tr("Right"));

    ImGui::Dummy({ radius * 4 + spacing + 20, radius * 2 + 26 });
}

void GamepadPanel::renderTriggers(GamepadManager& g) {
    ImGui::Text(tr("Triggers"));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();

    float lt = std::max(0.0f, g.getAxisValue(mIndex, SDL_GAMEPAD_AXIS_LEFT_TRIGGER));
    float rt = std::max(0.0f, g.getAxisValue(mIndex, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
    ImVec2 sz{ 28.0f, 100.0f };
    drawTrigger(dl, { p.x + 10,                 p.y }, sz, lt, "L2");
    const float column = std::max(58.0f, ImGui::CalcTextSize("L2 100%").x + 10.0f);     // le texte sous une gâchette ne touche pas l'autre
    drawTrigger(dl, { p.x + 10 + column,        p.y }, sz, rt, "R2");

    ImGui::Dummy({ 10 + 2 * column, sz.y + ImGui::GetTextLineHeight() + 6 });
}

void GamepadPanel::renderButtons(GamepadManager& g) {
    ImGui::Text(tr("Buttons"));
    ImVec2 cellSz{ ImGui::GetFontSize() * 4.0f, ImGui::GetFrameHeight() };
    int cols = 5;
    for (int i = 0; i < kStickButtonCount; ++i) {
        bool down = g.isButtonDown(mIndex, i);
        ImGui::PushStyleColor(ImGuiCol_Button,
            down ? ImVec4(0.25f, 0.75f, 0.95f, 1.0f)
                 : ImVec4(0.20f, 0.20f, 0.22f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text,
            down ? ImVec4(0.05f, 0.05f, 0.08f, 1.0f)
                 : ImVec4(0.78f, 0.78f, 0.82f, 1.0f));
        ImGui::Button(buttonName(i), cellSz);
        ImGui::PopStyleColor(2);
        if ((i + 1) % cols != 0) ImGui::SameLine();
    }
}

void GamepadPanel::renderGyroSphere(GamepadManager& g, double dt) {
    ImGui::Text(tr("Gyroscope"));
    if (!g.hasGyro(mIndex)) {
        ImGui::TextDisabled(tr("  (this controller has no gyro sensor)"));
        return;
    }
    float gx, gy, gz;
    g.getGyro(mIndex, gx, gy, gz);  // deg/s, already calibrated

    // Integrate over dt with a soft decay so the cube returns to rest.
    mGyroAccumX += gx * static_cast<float>(dt);
    mGyroAccumY += gy * static_cast<float>(dt);
    mGyroAccumZ += gz * static_cast<float>(dt);
    const float kDecay = std::pow(0.97f, static_cast<float>(dt) * 60.0f);
    mGyroAccumX *= kDecay;
    mGyroAccumY *= kDecay;
    mGyroAccumZ *= kDecay;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float size = 110.0f;
    ImVec2 center{ p.x + size * 0.5f + 10, p.y + size * 0.5f + 10 };
    dl->AddCircle(center, size * 0.5f + 6, IM_COL32(60, 60, 70, 255), 48, 1.0f);
    drawGyroCube(dl, center, size, mGyroAccumX, mGyroAccumY, mGyroAccumZ);

    ImGui::Dummy({ size + 20, size + 20 });
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::Text(tr("Live (deg/s)"));
    ImGui::Text("  X: %+6.1f", gx);
    ImGui::Text("  Y: %+6.1f", gy);
    ImGui::Text("  Z: %+6.1f", gz);
    if (ImGui::SmallButton(trLabel("Reset rotation"))) {
        mGyroAccumX = mGyroAccumY = mGyroAccumZ = 0.0f;
    }
    ImGui::EndGroup();
}

void GamepadPanel::renderTouchpad(GamepadManager& g) {
    ImGui::Text(tr("Touchpad"));
    if (!g.hasTouchpad(mIndex)) {
        ImGui::TextDisabled(tr("  (no touchpad on this controller)"));
        return;
    }
    GamepadManager::TouchFinger f[2];
    int n = g.getTouchpadFingers(mIndex, f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float padW = 280.0f, padH = 130.0f;
    dl->AddRect(p, { p.x + padW, p.y + padH },
                IM_COL32(100, 100, 110, 255), 4.0f, 0, 1.5f);
    // finger colors
    const ImU32 cols[2] = {
        IM_COL32( 90, 170, 255, 230),
        IM_COL32(255, 100, 120, 230),
    };
    for (int i = 0; i < std::min(n, 2); ++i) {
        if (!f[i].down) continue;
        ImVec2 fp{ p.x + f[i].x * padW, p.y + f[i].y * padH };
        float r = 8.0f + f[i].pressure * 18.0f;
        dl->AddCircleFilled(fp, r, cols[i], 24);
        char lbl[4]; std::snprintf(lbl, sizeof(lbl), "F%d", i + 1);
        dl->AddText({ fp.x + r + 2, fp.y - 8 }, cols[i], lbl);
    }
    ImGui::Dummy({ padW + 10, padH + 10 });
}

void GamepadPanel::renderLED(GamepadManager& g, double now) {
    ImGui::Text(tr("Light bar (LED)"));
    if (!g.hasLED(mIndex)) {
        ImGui::TextDisabled(tr("  (no addressable LED on this controller)"));
        return;
    }
    ImGui::PushID("led");
    ImGui::SetNextItemWidth(200);
    ImGui::ColorEdit3("##ledColor", mLedRgb);
    ImGui::SameLine();
    const auto shine = [&](float r, float green, float b) {
        const auto byte = [](float v) { return static_cast<uint8_t>(std::round(v * 255.0f)); };
        g.setLED(mIndex, byte(r), byte(green), byte(b));
    };
    if (ImGui::Button(trLabel("Apply"))) shine(mLedRgb[0], mLedRgb[1], mLedRgb[2]);
    ImGui::PopID();

    // While cycling, rotate the hue.
    if (mLedCycling) {
        double t = now - mLedCycleStart;
        if (t > 3.0) {
            mLedCycling = false;
            shine(mLedRgb[0], mLedRgb[1], mLedRgb[2]);          // l'essai fini, la couleur choisie revient
        } else {
            float hue = static_cast<float>(std::fmod(t * 0.5, 1.0));
            float r, gg, b;
            ImGui::ColorConvertHSVtoRGB(hue, 1.0f, 1.0f, r, gg, b);
            shine(r, gg, b);
        }
    }
}

void GamepadPanel::renderTestButtons(GamepadManager& g, double now) {
    ImGui::Text(tr("Tests"));
    if (ImGui::Button(trLabel("Rumble test"))) {
        g.rumble(mIndex, 0.5f, 0.8f, 500);
    }
    sameLineIfFits(trLabel("Trigger rumble test"));
    if (ImGui::Button(trLabel("Trigger rumble test"))) {
        g.rumbleTriggers(mIndex, 0.7f, 0.7f, 500);
    }
    sameLineIfFits(trLabel("LED cycle 3s"));
    ImGui::BeginDisabled(!g.hasLED(mIndex));
    if (ImGui::Button(trLabel("LED cycle 3s"))) {
        mLedCycling    = true;
        mLedCycleStart = now;
    }
    ImGui::EndDisabled();
    sameLineIfFits(trLabel("Stop rumble"));
    if (ImGui::Button(trLabel("Stop rumble"))) {
        g.stopRumble(mIndex);
    }
}

// --- Shipped mapping presets (kept relative so they pick up from the
//     exe-local resources/mappings dir; load errors surface as toasts). ---
namespace {
struct ShippedPreset {
    const char* label;
    const char* path;
};
const ShippedPreset kShippedPresets[] = {
    { trLater("PS5 DualSense - VJ default"), "resources/mappings/ps5_vj_default.bbfx-gamepad-mapping" },
    { trLater("Xbox - DJ setup"),          "resources/mappings/xbox_dj_setup.bbfx-gamepad-mapping"  },
    { trLater("Switch Pro - Performance"),   "resources/mappings/switchpro_performance.bbfx-gamepad-mapping" },
};
} // namespace

void GamepadPanel::applyProfile(const std::string& path) {
    GamepadMappingProfile profile;
    std::string error;
    if (!profile.loadFromFile(path, error)) {
        ToastSystem::instance().toast(trWith("Mapping load failed: {}", error), ToastSeverity::Error, 5.0f);
        return;
    }
    // Les liaisons du profil prennent la place de celles de la manette ; MIDI et clavier restent.
    using Source = LearnBindingManager::SourceType;
    auto& bindings = LearnBindingManager::instance();
    int applied = 0, missing = 0;
    bindings.change(trWith("Apply mapping: {}", profile.name), [&] {
        for (size_t i = bindings.bindingCount(); i-- > 0;) {
            const auto source = bindings.getBinding(i).sourceType;
            if (source == Source::GamepadButton || source == Source::GamepadAxis) bindings.removeBindingAt(i);
        }
        for (const auto& entry : profile.mappings) {
            const auto* control = findGamepadControl(entry.source);
            if (entry.target.empty() || !control) continue;
            LearnBindingManager::Binding binding;
            binding.target = PortRef::split(entry.target);
            binding.sourceType = control->button ? Source::GamepadButton : Source::GamepadAxis;
            binding.sourceId = control->id;
            binding.scale = entry.scale; binding.offset = entry.offset; binding.invert = entry.invert;
            bindings.addBinding(binding);
            ++applied;
            if (binding.target.node != LearnBindingManager::kPerformance && !findInput(binding.target)) ++missing;
        }
    });
    const auto said = missing ? trWith("Applied mapping: {} ({} bindings, {} waiting for nodes that this project does not have: see the Learn panel)", profile.name, applied, missing)
                              : trWith("Applied mapping: {} ({} bindings)", profile.name, applied);
    ToastSystem::instance().toast(said, missing ? ToastSeverity::Warning : ToastSeverity::Info, missing ? 8.0f : 4.0f);
}

void GamepadPanel::renderPresets() {
    static int sSelected = 0;
    std::vector<const char*> items;
    for (auto& p : kShippedPresets) items.push_back(tr(p.label));
    ImGui::Spacing();
    ImGui::TextDisabled(tr("Mapping preset"));
    ImGui::SetNextItemWidth(260);
    assistant::nameItem("##gp_preset", {"Mapping preset", kShippedPresets[sSelected].label});
    ImGui::Combo("##gp_preset", &sSelected, items.data(), static_cast<int>(items.size()));
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Apply preset"))) applyProfile(kShippedPresets[sSelected].path);
}

void GamepadPanel::renderCalibration(GamepadManager& g, double now) {
    ImGui::Text(tr("Calibration"));
    if (!g.hasGyro(mIndex)) {
        ImGui::TextDisabled(tr("  (no gyro to calibrate)"));
        return;
    }
    if (mCalibrating) {
        double remain = 3.0 - (now - mCalibStartSec);
        if (remain <= 0.0) {
            g.calibrateGyro(mIndex);
            mCalibrating = false;
            ToastSystem::instance().toast(tr("Gyro calibrated"), ToastSeverity::Info, 3.0f);
        } else {
            ImGui::Text(tr("Keep the controller flat and still. Capturing in %.1fs..."), remain);
            float f = 1.0f - static_cast<float>(remain / 3.0);
            ImGui::ProgressBar(f, { 240, 0 });
            if (ImGui::SmallButton(trLabel("Cancel"))) mCalibrating = false;
        }
    } else {
        if (ImGui::Button(trLabel("Calibrate gyro"))) {
            mCalibrating   = true;
            mCalibStartSec = now;
        }
        ImGui::SameLine();
        ImGui::TextDisabled(tr("Pose the controller flat -> press."));
    }
}

void GamepadPanel::renderNames(GamepadManager& g) {
    if (const auto* control = mListener.moved(g, mIndex)) mLastMoved = control->name;
    ImGui::Text(tr("Last control moved: %s"), mLastMoved.empty() ? "-" : mLastMoved.c_str());
    ImGui::TextWrapped(tr("To bind a control, open the Learn panel (Ctrl+Shift+L) or press G in the Effect Rack (F9)."));
}

} // namespace bbfx
