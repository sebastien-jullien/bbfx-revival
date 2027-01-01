#include "ScoreTrack.h"
#include "../../core/Language.h"

#include "../LightLooks.h"
#include "../LightRig.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../nodes/FixtureNode.h"
#include "../nodes/SceneNode.h"
#include "../nodes/StepSequencerNode.h"
#include "../../audio/Music.h"
#include "../../core/Animator.h"
#include "../../core/Cued.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Transport.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

namespace bbfx {

static constexpr float kTrackHeight = 34.0f, kEdge = 6.0f;
/// Deux lignes de texte : la section, puis sa scène.
static float sectionHeight() { return std::max(32.0f, 2.0f * ImGui::GetTextLineHeight() + 6.0f); }

static ImU32 tint(float hue, float saturation, float value, int alpha) {
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(hue, saturation, value, r, g, b);
    return IM_COL32(static_cast<int>(r * 255), static_cast<int>(g * 255), static_cast<int>(b * 255), alpha);
}

void ScoreTrack::edit(const std::string& title, const std::function<void(Score&)>& change) {
    const Score before = Score::instance();
    Score after = before;
    change(after);
    if (after == before) return;
    // Un seul nom parti et un seul venu, pour autant de sections : l'une d'elles a changé de nom.
    const auto alone = [](const Score& in, const Score& other) {
        std::vector<std::string> names;
        for (const auto& s : in.sections)
            if (other.find(s.name) < 0) names.push_back(s.name);
        return names.size() == 1 ? names[0] : std::string();
    };
    std::string from, to;
    if (before.sections.size() == after.sections.size()) from = alone(before, after), to = alone(after, before);
    const auto tell = [](const std::string& gone, const std::string& come) { if (!gone.empty() && !come.empty() && onRename) onRename(gone, come); };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(title,
        [after, tell, from, to] { Score::instance() = after; tell(from, to); }, [before, tell, from, to] { Score::instance() = before; tell(to, from); }));
}

void ScoreTrack::append() {
    edit(tr("Add a section"), [](Score& score) {
        ScoreSection section;
        section.name = trWith("Section {}", score.sections.size() + 1);
        if (!score.sections.empty()) section.bar = score.sections.back().bar + score.sections.back().bars;
        section.hue = std::fmod(static_cast<float>(score.sections.size()) * 0.17f + 0.55f, 1.0f);
        score.insert(std::move(section));
    });
}

void ScoreTrack::jumpTo(const std::string& name) {
    const auto& score = Score::instance();
    const int index = score.find(name);
    if (index < 0) return;
    auto& transport = Transport::instance();
    const double start = score.sections[index].start();
    if (transport.getPendingJump() == start) transport.cancelJump();
    else transport.jump(start, Score::kBeatsPerBar);
}

float ScoreTrack::height() const {
    return sectionHeight() + (Music::instance().getPath().empty() ? 0.0f : kTrackHeight);
}

std::optional<ImVec2> ScoreTrack::pointOf(const std::string& name, float part) const {
    const auto& score = Score::instance();
    const int index = score.find(name);
    if (index < 0) return std::nullopt;
    const auto& s = score.sections[index];
    return ImVec2{mView.x(s.start() + s.length() * part), mTop + sectionHeight() / 2};
}

void ScoreTrack::letGo() {
    if (!mDrag || mDrawnFrame == ImGui::GetFrameCount()) return;
    Score::instance() = mDrag->before;
    mDrag.reset();
}

void ScoreTrack::render(const View& view) {
    mDrawnFrame = ImGui::GetFrameCount();
    mView = view;
    float top = view.pos.y;
    auto* draw = ImGui::GetWindowDrawList();
    const ImU32 label = IM_COL32(150, 150, 150, 220);
    if (!Music::instance().getPath().empty()) {
        draw->AddText({view.pos.x - view.header + 4.0f, top + 9.0f}, label, tr("Track"));
        draw->PushClipRect({view.pos.x, top}, {view.pos.x + view.width, top + kTrackHeight}, true);
        drawTrack(view, top);
        draw->PopClipRect();
        top += kTrackHeight;
    }
    mTop = top;
    draw->AddText({view.pos.x - view.header + 4.0f, top + 8.0f}, label, tr("Sections"));
    ImGui::SetCursorScreenPos({view.pos.x - 24.0f, top + 5.0f});
    if (ImGui::SmallButton("+##section")) append();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Add a section after the last one"));
    ImGui::PushClipRect({view.pos.x, top}, {view.pos.x + view.width, top + sectionHeight()}, true);
    drawSections(view, top);
    ImGui::PopClipRect();
    menu();
}

// ── Morceau ─────────────────────────────────────────────────────────────────

void ScoreTrack::drawTrack(const View& view, float top) const {
    const auto& music = Music::instance();
    const auto& map = music.getMap();
    auto* draw = ImGui::GetWindowDrawList();
    const float bottom = top + kTrackHeight - 3.0f;
    draw->AddRectFilled({view.pos.x, top}, {view.pos.x + view.width, bottom}, IM_COL32(0, 0, 0, 70));
    if (!music.isReady()) {
        const bool lost = !music.isLoading();
        draw->AddText({view.pos.x + 6.0f, top + 9.0f}, lost ? IM_COL32(255, 110, 90, 255) : IM_COL32(200, 200, 200, 255),
                      lost ? trWith("Missing: {}", music.getPath()).c_str() : tr("Loading..."));
        return;
    }
    // Grave, médium et aigu superposés, du plus large au plus fin.
    static const ImU32 colours[] = {IM_COL32(40, 110, 220, 210), IM_COL32(60, 200, 170, 200), IM_COL32(255, 235, 170, 200)};
    const auto& levels = map.levels;
    if (!levels[0].empty()) {
        constexpr float kStep = 2.0f;
        const float middle = (top + bottom) / 2, half = (bottom - top) / 2;
        for (float x = view.pos.x; x < view.pos.x + view.width; x += kStep) {
            const double from = map.secondsAt(view.beat(x)), to = map.secondsAt(view.beat(x + kStep));
            const auto first = static_cast<long long>(std::floor(from * TrackMap::kLevelRate));
            const auto last = std::max(first + 1, static_cast<long long>(std::floor(to * TrackMap::kLevelRate)));
            for (int band = 0; band < 3; ++band) {
                int peak = 0;
                for (auto i = std::max(0LL, first); i < std::min(last, static_cast<long long>(levels[band].size())); ++i)
                    peak = std::max(peak, static_cast<int>(levels[band][static_cast<std::size_t>(i)]));
                const float h = half * static_cast<float>(peak) / 255.0f * (1.0f - 0.22f * static_cast<float>(band));
                if (h > 0.5f) draw->AddRectFilled({x, middle - h}, {x + kStep, middle + h}, colours[band]);
            }
        }
    }
    if (!music.isAnalyzed()) {
        char text[48];
        std::snprintf(text, sizeof(text), tr("Listening to the track... %d%%"), static_cast<int>(music.getProgress() * 100.0f));
        draw->AddText({view.pos.x + 6.0f, top + 9.0f}, IM_COL32(230, 230, 230, 255), text);
    }
}

// ── Sections ────────────────────────────────────────────────────────────────

void ScoreTrack::drawSections(const View& view, float top) {
    auto& score = Score::instance();
    auto* draw = ImGui::GetWindowDrawList();
    const float bottom = top + sectionHeight() - 3.0f;
    const auto pending = Transport::instance().getPendingJump();
    const double now = RootTimeNode::instance() ? RootTimeNode::instance()->getExactBeat() : 0.0;
    const int playing = score.sectionAt(now);
    if (score.sections.empty())
        draw->AddText({view.pos.x + 6.0f, top + 8.0f}, IM_COL32(130, 130, 130, 220), tr("No section yet: press +, or double-click here."));

    std::vector<double> lights;             // battements où la partition change la lumière
    for (const auto& cue : score.cues)
        if (LightRig::isAction(cue.action) && !cue.every)
            for (const double beat : score.instants(cue)) lights.push_back(beat);

    bool overSection = false;
    for (int i = 0; i < static_cast<int>(score.sections.size()); ++i) {
        const auto& s = score.sections[i];
        const float x0 = view.x(s.start()), x1 = view.x(s.start() + s.length());
        if (x1 < view.pos.x || x0 > view.pos.x + view.width) continue;
        const bool next = pending && *pending == s.start();
        const bool blink = next && std::fmod(ImGui::GetTime(), 0.5) < 0.25;
        draw->AddRectFilled({x0 + 1, top}, {x1 - 1, bottom}, tint(s.hue, 0.65f, i == playing ? 0.75f : 0.45f, 230), 3.0f);
        draw->AddRect({x0 + 1, top}, {x1 - 1, bottom}, blink ? IM_COL32(255, 230, 60, 255) : i == mSelected ? IM_COL32(255, 255, 255, 230) : IM_COL32(255, 255, 255, 70), 3.0f, 0, blink ? 2.5f : 1.0f);
        draw->PushClipRect({x0, top}, {x1 - 4, bottom}, true);
        draw->AddText({x0 + 6, top + 1}, IM_COL32(255, 255, 255, 240), Language::instance().partName(s.name).c_str());
        if (!s.scene.empty()) {
            const bool known = SceneNode::find(s.scene) != nullptr;
            const std::string text = s.transition == "cut" ? s.scene : s.scene + "  (" + Language::instance().choiceName("Score", s.transition) + ")";
            draw->AddText({x0 + 6, top + 1 + ImGui::GetTextLineHeight()}, known ? IM_COL32(220, 220, 220, 190) : IM_COL32(255, 120, 100, 255), text.c_str());
        }
        // Un trait par plan de caméra, une rampe pour le passage d'entrée.
        for (const auto& shot : s.shots) draw->AddLine({view.x(s.start() + shot.beat), bottom - 6}, {view.x(s.start() + shot.beat), bottom}, IM_COL32(255, 255, 255, 220), 2.0f);
        // En haut, un trait ambré par changement de lumière.
        for (const double beat : lights)
            if (beat >= s.start() && beat < s.start() + s.length()) draw->AddLine({view.x(beat) + 1, top + 1}, {view.x(beat) + 1, top + 7}, IM_COL32(255, 200, 80, 255), 2.0f);
        if (!s.scene.empty() && s.transition != "cut" && s.transitionBeats > 0.0)
            draw->AddTriangleFilled({x0 + 1, bottom}, {view.x(s.start() + std::min(s.transitionBeats, s.length())), bottom}, {view.x(s.start() + std::min(s.transitionBeats, s.length())), bottom - 7}, IM_COL32(255, 255, 255, 70));
        draw->PopClipRect();

        const auto grab = [&](const char* id, float from, float to, Drag::Part part) {
            ImGui::SetCursorScreenPos({from, top});
            ImGui::PushID(i);
            ImGui::InvisibleButton(id, {std::max(1.0f, to - from), bottom - top});
            ImGui::PopID();
            overSection |= ImGui::IsItemHovered() || ImGui::IsItemActive();
            if (part != Drag::Part::Whole && (ImGui::IsItemHovered() || ImGui::IsItemActive())) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
            if (ImGui::IsItemActivated()) {
                mSelected = i;
                mDrag = Drag{part, score, i, view.beat(ImGui::GetMousePos().x) - s.start()};
            }
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) jumpTo(s.name);
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                mSelected = i;
                std::snprintf(mName, sizeof(mName), "%s", Language::instance().partName(s.name).c_str());
                ImGui::OpenPopup("SectionMenu");
            }
            if (part == Drag::Part::Whole && ImGui::IsItemHovered() && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
                ImGui::SetTooltip(tr("%s: bars %d to %d\nDouble-click: go there at the end of the bar. Right-click: scene, shots, lights, patterns."),
                                  Language::instance().partName(s.name).c_str(), s.bar + 1, s.bar + s.bars);
        };
        // Les bords d'abord : ils passent devant le corps.
        grab("left", x0, x0 + kEdge, Drag::Part::Left);
        grab("right", x1 - kEdge, x1, Drag::Part::Right);
        grab("body", x0 + kEdge, x1 - kEdge, Drag::Part::Whole);
    }

    if (mDrag) {
        const auto& from = mDrag->before.sections[mDrag->index];
        Score moved = mDrag->before;
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left) || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            const double mouse = view.beat(ImGui::GetMousePos().x);
            const int bar = static_cast<int>(std::lround(mouse / Score::kBeatsPerBar));
            const bool far = std::abs(ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x) > 0.0f || Score::instance() != mDrag->before;
            if (far) {
                if (mDrag->part == Drag::Part::Whole)
                    moved.place(mDrag->index, static_cast<int>(std::lround((mouse - mDrag->grabbed) / Score::kBeatsPerBar)), from.bars);
                else {
                    // Un bord s'arrête à la voisine.
                    const auto& all = mDrag->before.sections;
                    const int low = mDrag->index > 0 ? all[mDrag->index - 1].bar + all[mDrag->index - 1].bars : 0;
                    const int high = mDrag->index + 1 < static_cast<int>(all.size()) ? all[mDrag->index + 1].bar : 1 << 20;
                    auto& s = moved.sections[mDrag->index];
                    if (mDrag->part == Drag::Part::Left) {
                        s.bar = std::clamp(bar, low, from.bar + from.bars - 1);
                        s.bars = from.bar + from.bars - s.bar;
                    } else {
                        s.bars = std::clamp(bar, from.bar + 1, high) - from.bar;
                    }
                }
            }
        }
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            score = moved;
        } else {
            score = mDrag->before;
            const std::string name = from.name, shown = Language::instance().partName(name);
            edit(mDrag->part == Drag::Part::Whole ? trWith("Move {}", shown) : trWith("Resize {}", shown), [&](Score& s) { s = moved; });
            mSelected = score.find(name);
            mDrag.reset();
        }
    }

    // Double-clic dans le vide : une section de quatre mesures à cet endroit.
    const ImVec2 mouse = ImGui::GetMousePos();
    if (!overSection && !mDrag && ImGui::IsWindowHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) &&
        mouse.y >= top && mouse.y < bottom && mouse.x >= view.pos.x && mouse.x < view.pos.x + view.width)
        edit(tr("Add a section"), [&](Score& s) {
            ScoreSection section;
            section.name = trWith("Section {}", s.sections.size() + 1);
            section.bar = static_cast<int>(view.beat(mouse.x) / Score::kBeatsPerBar);
            section.bars = 4;
            section.hue = std::fmod(static_cast<float>(s.sections.size()) * 0.17f + 0.55f, 1.0f);
            s.insert(std::move(section));
        });
}

// ── Menu d'une section ──────────────────────────────────────────────────────

/// Nœuds qu'une section peut lancer comme plan ou animation.
static std::vector<std::string> launchable() {
    std::vector<std::string> names;
    for (const auto& name : Animator::instance()->getRegisteredNodeNames()) {
        auto* node = Animator::instance()->getRegisteredNode(name);
        if (node->getTypeName() == "SceneNode") continue;
        if (dynamic_cast<Cued*>(node) || node->getInputs().count("trigger") || node->getInputs().count("activate")) names.push_back(name);
    }
    return names;
}

/// Un geste de lumière, dit avec les mots du pupitre.
static std::string lightGesture(const std::string& action) {
    if (const auto look = LightRig::lookOf(action); !look.empty()) return trWith("Look {}", Language::instance().partName(look));
    const auto colon = action.find(':');
    const auto kind = action.substr(0, colon), how = colon == std::string::npos ? std::string() : action.substr(colon + 1);
    if (kind == "blackout") return tr(how == "off" ? "End of the blackout" : "Blackout");
    if (kind == "freeze") return tr(how == "off" ? "End of the freeze" : "Freeze");
    if (kind == "flash") return tr("Flash");
    return std::string(tr("Master")) + ' ' + how;
}

/// La mesure où poser un plan ou un changement de lumière ; les deux listes du menu ont la même.
static int barField(int bars) {
    static int atBar = 1;
    ImGui::SetNextItemWidth(80.0f);
    if (ImGui::InputInt("##atBar", &atBar)) atBar = std::clamp(atBar, 1, bars);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(200.0f);
    return std::min(atBar, bars);
}

/// Ce que la lumière fait pendant cette section : états, noir, figer, posés à une mesure.
void ScoreTrack::lightMenu(int index) {
    const auto& score = Score::instance();
    const ScoreSection s = score.sections[index];
    struct Change { std::size_t cue; double beat; };
    std::vector<Change> changes;
    for (std::size_t k = 0; k < score.cues.size(); ++k) {
        if (!LightRig::isAction(score.cues[k].action)) continue;
        for (const double beat : score.instants(score.cues[k]))
            if (beat >= s.start() && beat < s.start() + s.length()) { changes.push_back({k, beat - s.start()}); break; }
    }
    const auto looks = LightLooks::instance().names();
    if (changes.empty() && looks.empty() && Animator::instance()->nodesOf<FixtureNode>().empty()) return;       // un projet sans lampes
    std::stable_sort(changes.begin(), changes.end(), [](const Change& a, const Change& b) { return a.beat < b.beat; });

    ImGui::SeparatorText(tr("Lights"));
    ImGui::PushID("lights");
    const std::string title = trWith("Lights of {}", Language::instance().partName(s.name));
    for (std::size_t k = 0; k < changes.size(); ++k) {
        ImGui::PushID(static_cast<int>(k));
        ImGui::Text(tr("Bar %.4g: %s"), changes[k].beat / Score::kBeatsPerBar + 1.0, lightGesture(score.cues[changes[k].cue].action).c_str());
        ImGui::SameLine();
        const bool removed = ImGui::SmallButton(trLabel("Remove"));
        ImGui::PopID();
        if (!removed) continue;
        edit(title, [&](Score& all) { all.cues.erase(all.cues.begin() + static_cast<std::ptrdiff_t>(changes[k].cue)); });
        break;              // les rangs suivants ont bougé
    }
    const int bar = barField(s.bars);
    if (ImGui::BeginCombo(trLabel("Add at this bar"), tr("Choose..."))) {
        const auto offer = [&](const std::string& action) {
            if (!ImGui::Selectable((lightGesture(action) + "###" + action).c_str())) return;
            const double beat = (bar - 1) * Score::kBeatsPerBar;
            edit(title, [&](Score& all) {
                // Deux états, ou le noir et sa fin, à la même mesure : le dernier choisi remplace l'autre.
                const auto kind = action.substr(0, action.find(':'));
                std::erase_if(all.cues, [&](const ScoreCue& cue) { return cue.section == s.name && cue.on == "beat" && cue.beat == beat && cue.action.substr(0, cue.action.find(':')) == kind; });
                all.cues.push_back({action, "beat", beat, s.name});
            });
        };
        for (const auto& look : looks) offer("look:" + look);
        if (looks.empty()) ImGui::TextDisabled("%s", tr("(no look kept yet)"));
        ImGui::Separator();
        for (const char* action : {"blackout:on", "blackout:off", "freeze:on", "freeze:off"}) offer(action);
        ImGui::EndCombo();
    }
    ImGui::PopID();
}

void ScoreTrack::menu() {
    if (!ImGui::BeginPopup("SectionMenu")) return;
    const auto& score = Score::instance();
    const int index = mSelected;
    if (index < 0 || index >= static_cast<int>(score.sections.size())) { ImGui::EndPopup(); return; }
    const ScoreSection s = score.sections[index];
    const auto change = [&](const char* title, const std::function<void(ScoreSection&)>& what) {
        edit(trWith(title, Language::instance().partName(s.name)), [&](Score& all) { what(all.sections[index]); });
    };

    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::InputText(trLabel("Name"), mName, sizeof(mName), ImGuiInputTextFlags_EnterReturnsTrue) && mName[0]) {
        edit(trWith("Rename {}", Language::instance().partName(s.name)), [&](Score& all) { all.rename(index, Language::instance().partCalled(mName)); });
        ImGui::CloseCurrentPopup();
    }
    static float hue = 0.0f;
    if (ImGui::IsWindowAppearing()) hue = s.hue;
    ImGui::SetNextItemWidth(200.0f);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, tint(hue, 0.7f, 0.9f, 255));
    ImGui::SliderFloat(trLabel("Color"), &hue, 0.0f, 1.0f, "");
    ImGui::PopStyleColor();
    if (ImGui::IsItemDeactivatedAfterEdit()) change(trLater("Color of {}"), [](ScoreSection& all) { all.hue = hue; });

    ImGui::SeparatorText(tr("On screen"));
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::BeginCombo(trLabel("Scene"), s.scene.empty() ? tr("(the one before goes on)") : s.scene.c_str())) {
        if (ImGui::Selectable(trLabel("(the one before goes on)"), s.scene.empty())) change(trLater("Scene of {}"), [](ScoreSection& all) { all.scene.clear(); });
        for (const auto& name : Animator::instance()->getRegisteredNodeNames())
            if (SceneNode::find(name) && ImGui::Selectable(name.c_str(), name == s.scene)) change(trLater("Scene of {}"), [&](ScoreSection& all) { all.scene = name; });
        ImGui::EndCombo();
    }
    if (!s.scene.empty()) {
        ImGui::SetNextItemWidth(200.0f);
        if (ImGui::BeginCombo(trLabel("Transition"), Language::instance().choiceName("Score", s.transition).c_str())) {
            for (const auto& kind : transitionNames())
                if (ImGui::Selectable(Language::instance().choiceLabel("Score", kind).c_str(), kind == s.transition)) change(trLater("Transition of {}"), [&](ScoreSection& all) {
                    all.transition = kind;
                    if (kind != "cut" && all.transitionBeats <= 0.0) all.transitionBeats = Score::kBeatsPerBar;
                });
            ImGui::EndCombo();
        }
        if (s.transition != "cut") {
            static float beats = 0.0f;
            if (!ImGui::IsAnyItemActive()) beats = static_cast<float>(s.transitionBeats);
            ImGui::SetNextItemWidth(200.0f);
            ImGui::SliderFloat(trLabel("Beats"), &beats, 0.0f, 32.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
            if (ImGui::IsItemDeactivatedAfterEdit()) change(trLater("Transition of {}"), [](ScoreSection& all) { all.transitionBeats = std::round(beats * 2.0f) / 2.0f; });
        }
    }

    ImGui::SeparatorText(tr("Shots and animations"));
    for (int k = 0; k < static_cast<int>(s.shots.size()); ++k) {
        ImGui::PushID(k);
        ImGui::Text(tr("Bar %.4g: %s"), s.shots[k].beat / Score::kBeatsPerBar + 1.0, s.shots[k].node.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Remove"))) change(trLater("Shots of {}"), [&](ScoreSection& all) { all.shots.erase(all.shots.begin() + k); });
        ImGui::PopID();
    }
    const int bar = barField(s.bars);
    if (ImGui::BeginCombo(trLabel("Add at this bar"), tr("Choose..."))) {
        const auto names = launchable();
        for (const auto& name : names)
            if (ImGui::Selectable(name.c_str())) change(trLater("Shots of {}"), [&](ScoreSection& all) {
                all.shots.push_back({name, static_cast<double>((bar - 1) * Score::kBeatsPerBar)});
                std::stable_sort(all.shots.begin(), all.shots.end(), [](const auto& a, const auto& b) { return a.beat < b.beat; });
            });
        if (names.empty()) ImGui::TextDisabled(tr("Nothing to launch: add a shot or an animation node"));
        ImGui::EndCombo();
    }
    lightMenu(index);

    std::vector<std::string> sequencers;
    for (const auto& name : Animator::instance()->getRegisteredNodeNames())
        if (dynamic_cast<StepSequencerNode*>(Animator::instance()->getRegisteredNode(name))) sequencers.push_back(name);
    if (!sequencers.empty()) ImGui::SeparatorText(tr("Patterns"));
    for (const auto& name : sequencers) {
        const auto it = std::find_if(s.patterns.begin(), s.patterns.end(), [&](const auto& p) { return p.node == name; });
        ImGui::SetNextItemWidth(200.0f);
        if (!ImGui::BeginCombo(name.c_str(), it == s.patterns.end() ? tr("(unchanged)") : it->pattern.c_str())) continue;
        const auto choose = [&](const std::string& pattern) {
            change(trLater("Patterns of {}"), [&](ScoreSection& all) {
                std::erase_if(all.patterns, [&](const auto& p) { return p.node == name; });
                if (!pattern.empty()) all.patterns.push_back({name, pattern});
            });
        };
        if (ImGui::Selectable(trLabel("(unchanged)"), it == s.patterns.end())) choose("");
        for (const auto& pattern : StepSequencerNode::patternNames())
            if (ImGui::Selectable(pattern.c_str(), it != s.patterns.end() && it->pattern == pattern)) choose(pattern);
        ImGui::EndCombo();
    }

    ImGui::Separator();
    if (ImGui::MenuItem(trLabel("Go there at the end of the bar"))) jumpTo(s.name);
    if (ImGui::MenuItem(trLabel("Loop this section")) && onLoop) onLoop(s.start(), s.start() + s.length());
    if (ImGui::MenuItem(trLabel("Duplicate"))) edit(trWith("Duplicate {}", Language::instance().partName(s.name)), [&](Score& all) { all.duplicate(index); });
    if (ImGui::MenuItem(trLabel("Delete"))) {
        edit(trWith("Delete {}", Language::instance().partName(s.name)), [&](Score& all) { all.erase(index); });
        mSelected = -1;
    }
    ImGui::EndPopup();
}

} // namespace bbfx
