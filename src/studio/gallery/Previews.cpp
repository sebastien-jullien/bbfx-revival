#include "Previews.h"
#include "../../core/KeptGlState.h"

#include <stb_image.h>

#include <chrono>
#include <cmath>
#include <cstdio>

namespace bbfx {

namespace {
constexpr int kReadersAtOnce = 3;
constexpr float kForgetAfter = 2.0f;
const std::string kFolder = "resources/pack/thumbs/";
} // namespace

Previews::Pixels Previews::read(const std::string& file) {
    Pixels out;
    int channels = 0;
    if (unsigned char* data = stbi_load(file.c_str(), &out.width, &out.height, &channels, 3)) {
        out.data.assign(data, data + static_cast<std::size_t>(out.width) * out.height * 3);
        stbi_image_free(data);
    }
    return out;
}

Previews::Frame Previews::at(const std::string& name, double seconds, bool backAndForth) {
    auto known = mSheets.find(name);
    if (known == mSheets.end()) {
        if (mReading >= kReadersAtOnce) return {};
        known = mSheets.try_emplace(name).first;
        known->second.reading = std::async(std::launch::async, &Previews::read, kFolder + name + ".jpg");
        ++mReading;
    }
    Sheet& sheet = known->second;
    sheet.unseen = 0.0f;
    if (!sheet.ready) return {};
    constexpr int count = kColumns * kRows;
    const int step = static_cast<int>(seconds * kRate);
    int index = step % count;
    if (backAndForth) {
        constexpr int cycle = 2 * count - 2;
        index = step % cycle;
        if (index >= count) index = cycle - index;
    }
    // Un demi-point de marge : les images voisines de la planche ne débordent pas.
    const float dx = 0.5f / sheet.texture.width(), dy = 0.5f / sheet.texture.height();
    const float x = static_cast<float>(index % kColumns) / kColumns, y = static_cast<float>(index / kColumns) / kRows;
    return {static_cast<ImTextureID>(sheet.texture.id()), {x + dx, y + dy}, {x + 1.0f / kColumns - dx, y + 1.0f / kRows - dy}};
}

void Previews::update(float dt) {
    for (auto it = mSheets.begin(); it != mSheets.end();) {
        Sheet& sheet = it->second;
        sheet.unseen += dt;
        if (sheet.reading.valid()) {
            if (sheet.reading.wait_for(std::chrono::seconds(0)) != std::future_status::ready) { ++it; continue; }
            const Pixels pixels = sheet.reading.get();
            --mReading;
            sheet.missing = pixels.data.empty();
            if (!sheet.missing) {
                // Une texture neuve est vidée en y dessinant : sans cette protection, OGRE continuerait d'y dessiner.
                const KeptGlState kept;
                sheet.texture.ensure(pixels.width, pixels.height, GL_RGB8);
                GLint alignment = 4;
                glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
                glBindTexture(GL_TEXTURE_2D, sheet.texture.id());
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pixels.width, pixels.height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data.data());
                glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
                sheet.ready = true;
            }
        }
        // Une planche absente reste connue : on ne la cherche pas à chaque image.
        if (sheet.ready && sheet.unseen > kForgetAfter) it = mSheets.erase(it);
        else ++it;
    }
}

void Previews::clear() {
    mSheets.clear();        // attend la fin des lectures en cours
    mReading = 0;
}

int Previews::loadedCount() const {
    int count = 0;
    for (const auto& [name, sheet] : mSheets) count += sheet.ready;
    return count;
}

std::vector<std::string> Previews::spoiled() const {
    std::vector<std::string> names;
    const KeptGlState kept;
    for (const auto& [name, sheet] : mSheets) {
        if (!sheet.ready) continue;
        const Pixels wanted = read(kFolder + name + ".jpg");
        std::vector<unsigned char> shown(wanted.data.size());
        GLint alignment = 4;
        glGetIntegerv(GL_PACK_ALIGNMENT, &alignment);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glBindTexture(GL_TEXTURE_2D, sheet.texture.id());
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, shown.data());
        glPixelStorei(GL_PACK_ALIGNMENT, alignment);
        if (shown != wanted.data) names.push_back(name);
    }
    return names;
}

} // namespace bbfx
