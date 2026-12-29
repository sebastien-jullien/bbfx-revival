#include "ExportDialog.h"
#include "../panels/PanelText.h"
#include "../../core/Language.h"
#include "../OpenExternal.h"
#include "../StudioEngine.h"
#include "../../audio/Music.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Score.h"
#include "../../core/UserPaths.h"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace bbfx {

static constexpr const char* kTitle = trLater("Export");
static const ImVec4 kWrong{1.0f, 0.45f, 0.35f, 1.0f};

/// Fin du show, en battements : celle de la partition ou du morceau.
double ExportDialog::showEnd() {
    const auto& score = Score::instance();
    double end = score.sections.empty() ? 0.0 : score.sections.back().start() + score.sections.back().length();
    if (const auto& music = Music::instance(); music.isReady()) end = std::max(end, std::floor(music.getMap().beatAt(music.getMap().duration)));
    return end;
}

std::string ExportDialog::freshTarget() const {
    return UserPaths::datedFile(UserPaths::documentsDir("exports"), mVideo ? ".mp4" : "").string();
}

void ExportDialog::open() {
    if (mExporter.isExporting()) return;
    if (VideoEncoder::findFFmpeg().empty()) mVideo = false;
    mTarget = freshTarget();
    mPart = showEnd() > 0.0 ? Part::Whole : Part::Playhead;
    mTake.reset();
    mStarted = false;
    mOpen = true;
}

void ExportDialog::open(std::shared_ptr<const Take> take) {
    open();
    if (!mOpen) return;
    mTake = std::move(take);
    mPart = Part::Take;
}

ShowExporter::Job ExportDialog::job() const {
    ShowExporter::Job job{mTarget, mVideo, mWidth, mHeight, mFps};
    const double now = RootTimeNode::instance()->getExactBeat();
    switch (mPart) {
        case Part::Playhead: job.from = now; job.to = now + mSeconds * RootTimeNode::instance()->getBPM() / 60.0; break;
        case Part::Whole: job.from = 0.0; job.to = showEnd(); break;
        case Part::Bars: job.from = (mFirstBar - 1) * Score::kBeatsPerBar; job.to = mLastBar * Score::kBeatsPerBar; break;
        case Part::Section: {
            const auto& score = Score::instance();
            const int index = score.find(mSection);
            job.from = index < 0 ? 0.0 : score.sections[index].start();
            job.to = index < 0 ? 0.0 : job.from + score.sections[index].length();
            break;
        }
        case Part::Take: job.take = mTake; break;
    }
    job.loop = mLoop && (mPart == Part::Section || mPart == Part::Bars);
    return job;
}

void ExportDialog::renderSettings(StudioEngine& engine) {
    const bool encoder = !VideoEncoder::findFFmpeg().empty();
    int kind = mVideo ? 0 : 1;
    ImGui::BeginDisabled(!encoder);
    ImGui::RadioButton(trLabel("MP4 video"), &kind, 0);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::RadioButton(trLabel("PNG images"), &kind, 1);
    if (mVideo != (kind == 0)) { mVideo = kind == 0; mTarget = freshTarget(); }
    if (!encoder) ImGui::TextWrapped(tr("ffmpeg is not installed on this PC: BBFx writes the images and the sound, to assemble in a video editor."));

    ImGui::SeparatorText(tr("Which part"));
    int part = static_cast<int>(mPart);
    if (mTake) ImGui::RadioButton(trLabel("The take"), &part, static_cast<int>(Part::Take));
    ImGui::RadioButton(trLabel("From the playhead"), &part, 0);
    ImGui::BeginDisabled(showEnd() <= 0.0);
    ImGui::RadioButton(trLabel("The whole show"), &part, 1);
    ImGui::EndDisabled();
    const auto& sections = Score::instance().sections;
    ImGui::BeginDisabled(sections.empty());
    ImGui::RadioButton(trLabel("One section"), &part, 2);
    ImGui::EndDisabled();
    ImGui::RadioButton(trLabel("Bars"), &part, 3);
    mPart = static_cast<Part>(part);
    ImGui::Indent();
    if (mPart == Part::Playhead) {
        ImGui::InputInt(trLabel("Duration (s)"), &mSeconds, 1, 5);
        mSeconds = std::clamp(mSeconds, 1, 3600);
    } else if (mPart == Part::Section) {
        if (Score::instance().find(mSection) < 0 && !sections.empty()) mSection = sections.front().name;
        if (ImGui::BeginCombo(trLabel("Section"), Language::instance().partName(mSection).c_str())) {
            for (const auto& s : sections) if (ImGui::Selectable(Language::instance().partLabel(s.name).c_str(), s.name == mSection)) mSection = s.name;
            ImGui::EndCombo();
        }
    } else if (mPart == Part::Bars) {
        ImGui::InputInt(trLabel("First bar"), &mFirstBar);
        ImGui::InputInt(trLabel("Last bar"), &mLastBar);
        mFirstBar = std::max(1, mFirstBar);
        mLastBar = std::max(mFirstBar, mLastBar);
    }
    if (mPart == Part::Section || mPart == Part::Bars) {
        ImGui::Checkbox(trLabel("Seamless loop"), &mLoop);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("The end joins the start: the clip can repeat without a visible cut."));
    }
    ImGui::Unindent();

    ImGui::SeparatorText(tr("Picture"));
    static constexpr struct { const char* name; int width, height; } sizes[] = {
        {"720p", 1280, 720}, {"1080p", 1920, 1080}, {"1440p", 2560, 1440}, {"4K", 3840, 2160}};
    for (const auto& size : sizes) {
        if (ImGui::RadioButton(size.name, mWidth == size.width && mHeight == size.height)) { mWidth = size.width; mHeight = size.height; }
        ImGui::SameLine();
    }
    ImGui::NewLine();
    ImGui::InputInt(trLabel("Width"), &mWidth, 16, 320);
    ImGui::InputInt(trLabel("Height"), &mHeight, 16, 180);
    for (const int fps : {25, 30, 50, 60}) {
        char label[24];
        std::snprintf(label, sizeof(label), "%d images/s", fps);
        if (ImGui::RadioButton(label, mFps == fps)) mFps = fps;
        ImGui::SameLine();
    }
    ImGui::NewLine();

    ImGui::SeparatorText(tr("Where"));
    ImGui::InputText(mVideo ? trLabel("File") : trLabel("Folder"), &mTarget);
    const auto wanted = job();
    const double seconds = wanted.take ? wanted.take->seconds() : std::max(0.0, wanted.to - wanted.from) * 60.0 / RootTimeNode::instance()->getBPM();
    ImGui::TextDisabled(tr("%d images, %d min %02d s%s"), static_cast<int>(std::lround(seconds * mFps)), static_cast<int>(seconds) / 60, static_cast<int>(seconds) % 60,
                        Music::instance().getClip() ? tr(", with the music") : "");
    if (!mExporter.getError().empty() && !mStarted) ImGui::TextColored(kWrong, "%s", mExporter.getError().c_str());
    ImGui::Separator();
    if (wideButton(trLabel("Start Export"), 200.0f)) mStarted = mExporter.start(engine, wanted);
    ImGui::SameLine();
    if (wideButton(trLabel("Cancel"), 100.0f) || ImGui::IsKeyPressed(ImGuiKey_Escape)) mOpen = false;
}

void ExportDialog::render(StudioEngine& engine) {
    if (!mOpen) return;
    if (!ImGui::IsPopupOpen(kTitle)) ImGui::OpenPopup(kTitle);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({520, 0});
    if (!ImGui::BeginPopupModal(trLabel(kTitle), nullptr, ImGuiWindowFlags_NoResize)) return;

    if (mExporter.isExporting()) {
        ImGui::TextWrapped("%s", mExporter.getJob().target.c_str());
        const int done = mExporter.getFrameCount(), total = mExporter.getTotal();
        char label[96];
        if (done == 0) std::snprintf(label, sizeof(label), "%s", tr("Preparing..."));
        else std::snprintf(label, sizeof(label), tr("Image %d / %d, %d min %02d s left"), done, total, static_cast<int>(mExporter.getRemaining()) / 60, static_cast<int>(mExporter.getRemaining()) % 60);
        ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(total), {-1, 0}, label);
        ImGui::Separator();
        if (wideButton(trLabel("Stop Export"), 150.0f)) mExporter.stop(engine);
    } else if (mStarted) {
        const auto& made = mExporter.getJob();
        const bool whole = mExporter.getFrameCount() == mExporter.getTotal();
        if (!mExporter.getError().empty()) ImGui::TextColored(kWrong, "%s", mExporter.getError().c_str());
        else if (whole) ImGui::Text(made.video ? tr("The video is ready (%d images):") : tr("%d images saved in:"), mExporter.getFrameCount());
        else if (made.video) ImGui::TextUnformatted(tr("Export stopped: nothing was kept."));
        else ImGui::Text(tr("Export stopped, %d images saved in:"), mExporter.getFrameCount());
        if (whole || !made.video) ImGui::TextWrapped("%s", made.target.c_str());
        if (!made.video && !mExporter.getSoundFile().empty()) ImGui::TextWrapped(tr("The music is beside them, in sound.wav."));
        ImGui::Separator();
        if (wideButton(trLabel("Open Folder"), 150.0f))
            openFolder(made.video ? std::filesystem::path(made.target).parent_path().string() : made.target);
        ImGui::SameLine();
        if (wideButton(trLabel("Close"), 100.0f) || ImGui::IsKeyPressed(ImGuiKey_Escape)) mOpen = false;
    } else {
        renderSettings(engine);
    }
    if (!mOpen) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

} // namespace bbfx
