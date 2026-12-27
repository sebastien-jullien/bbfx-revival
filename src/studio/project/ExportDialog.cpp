#include "ExportDialog.h"
#include "../OpenExternal.h"
#include "../StudioEngine.h"
#include "../../core/UserPaths.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_stdlib.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>

namespace bbfx {

void ExportDialog::open() {
    if (mExporting) return;
    mSettings.folder = UserPaths::datedFile(UserPaths::documentsDir("exports"), "").string();
    mFinished = false;
    mError.clear();
    mOpen = true;
}

void ExportDialog::render(StudioEngine& engine) {
    if (!mOpen) return;
    if (!ImGui::IsPopupOpen("Export Images")) ImGui::OpenPopup("Export Images");
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal("Export Images", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;

    if (mExporting) {
        ImGui::Text("Exporting to: %s", mSettings.folder.c_str());
        char label[64];
        snprintf(label, sizeof(label), "Image %d / %d", mCaptured, mTotal);
        ImGui::ProgressBar(static_cast<float>(mCaptured) / static_cast<float>(mTotal), {460, 0}, label);
        ImGui::Separator();
        if (ImGui::Button("Stop Export", {150, 0})) stop(engine);
    } else if (mFinished) {
        if (mError.empty()) ImGui::Text("%d images saved in:", mCaptured);
        else ImGui::TextColored({1.0f, 0.45f, 0.35f, 1.0f}, "%s", mError.c_str());
        ImGui::TextUnformatted(mSettings.folder.c_str());
        ImGui::Separator();
        if (ImGui::Button("Open Folder", {150, 0})) openFolder(mSettings.folder);
        ImGui::SameLine();
        if (ImGui::Button("Close", {100, 0}) || ImGui::IsKeyPressed(ImGuiKey_Escape)) mOpen = false;
    } else {
        ImGui::InputText("Folder", &mSettings.folder);
        ImGui::InputInt("Width", &mSettings.width, 16, 320);
        ImGui::InputInt("Height", &mSettings.height, 16, 180);
        ImGui::InputInt("Images per second", &mSettings.fps, 1, 10);
        ImGui::InputInt("Duration (s)", &mSettings.seconds, 1, 5);
        ImGui::TextDisabled("%d images, from the current position of the timeline", mSettings.fps * mSettings.seconds);
        if (!mError.empty()) ImGui::TextColored({1.0f, 0.45f, 0.35f, 1.0f}, "%s", mError.c_str());
        ImGui::Separator();
        if (ImGui::Button("Start Export", {200, 0})) start(engine, mSettings);
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {100, 0}) || ImGui::IsKeyPressed(ImGuiKey_Escape)) mOpen = false;
    }
    if (!mOpen) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

bool ExportDialog::start(StudioEngine& engine, const Settings& settings) {
    if (mExporting) return false;
    mSettings = settings;
    mSettings.width = std::clamp(mSettings.width, 64, 7680);
    mSettings.height = std::clamp(mSettings.height, 64, 4320);
    mSettings.fps = std::clamp(mSettings.fps, 1, 120);
    mSettings.seconds = std::clamp(mSettings.seconds, 1, 3600);
    mError.clear();
    std::error_code ec;
    std::filesystem::create_directories(mSettings.folder, ec);
    if (ec || !std::filesystem::is_directory(mSettings.folder, ec)) {
        mError = "This folder cannot be created.";
        return false;
    }
    if (std::filesystem::exists(std::filesystem::path(mSettings.folder) / "frame_000001.png", ec)) {
        mError = "This folder already holds an export: choose another one.";
        return false;
    }
    mTotal = mSettings.fps * mSettings.seconds;
    mCaptured = 0;
    mFinished = false;
    mExporting = true;
    engine.lockRenderSize(static_cast<uint32_t>(mSettings.width), static_cast<uint32_t>(mSettings.height));
    engine.setOfflineMode(mSettings.fps);
    SDL_GL_SetSwapInterval(0);   // aussi vite que le PC le peut
    if (mOnState) mOnState(true);
    std::cout << "[Export] " << mSettings.width << "x" << mSettings.height << " @" << mSettings.fps
              << " -> " << mSettings.folder << std::endl;
    return true;
}

void ExportDialog::captureFrame(StudioEngine& engine) {
    if (!mExporting) return;
    char name[32];
    snprintf(name, sizeof(name), "frame_%06d.png", mCaptured + 1);
    try {
        engine.saveFrame((std::filesystem::path(mSettings.folder) / name).string());
        ++mCaptured;
    } catch (const std::exception& e) {
        mError = "Image " + std::to_string(mCaptured + 1) + " could not be saved (disk full?).";
        std::cerr << "[Export] " << e.what() << std::endl;
        stop(engine);
        return;
    }
    if (mCaptured >= mTotal) stop(engine);
}

void ExportDialog::stop(StudioEngine& engine) {
    if (!mExporting) return;
    mExporting = false;
    mFinished = true;
    engine.setOnlineMode();
    engine.lockRenderSize(0, 0);
    SDL_GL_SetSwapInterval(1);
    if (mOnState) mOnState(false);
    std::cout << "[Export] " << mCaptured << " images -> " << mSettings.folder << "\n"
              << "  ffmpeg -framerate " << mSettings.fps << " -i \"" << mSettings.folder
              << "/frame_%06d.png\" -c:v libx264 -pix_fmt yuv420p out.mp4" << std::endl;
}

} // namespace bbfx
