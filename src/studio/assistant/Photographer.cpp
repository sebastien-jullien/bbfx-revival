#include "Photographer.h"
#include "../StudioEngine.h"
#include "../../core/KeptGlState.h"

#include <OgreImage.h>

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>

namespace bbfx::assistant {

static constexpr int kDelay = 3;        // images avant de relire la carte, qui a alors fini

Photographer::~Photographer() = default;

void Photographer::release() {
    for (auto& plate : mPlates) {
        gl::DeleteFramebuffers(1, &plate->framebuffer);
        gl::DeleteBuffers(1, &plate->buffer);
        glDeleteTextures(1, &plate->texture);
    }
    mPlates.clear();
    if (mSource) gl::DeleteFramebuffers(1, &mSource);
    mSource = 0;
}

void Photographer::take(GLuint framebuffer, int width, int height, int wanted, bool upsideDown, Got got) {
    if (width < 1 || height < 1) return got({});
    const int w = std::min(wanted, width) & ~1, h = std::max(1, static_cast<int>(std::lround(static_cast<double>(height) * w / width)));
    Plate* plate = nullptr;
    for (auto& one : mPlates)
        if (!one->got && one->width == w && one->height == h) plate = one.get();
    if (!plate) {
        plate = mPlates.emplace_back(std::make_unique<Plate>()).get();
        plate->width = w, plate->height = h;
        glGenTextures(1, &plate->texture);
        glBindTexture(GL_TEXTURE_2D, plate->texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        gl::GenFramebuffers(1, &plate->framebuffer);
        gl::BindFramebuffer(GL_FRAMEBUFFER, plate->framebuffer);
        gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, plate->texture, 0);
        gl::GenBuffers(1, &plate->buffer);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, plate->buffer);
        gl::BufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(w) * h * 4, nullptr, GL_STREAM_READ);
    }
    glDisable(GL_SCISSOR_TEST);
    gl::BindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
    glReadBuffer(framebuffer ? GL_COLOR_ATTACHMENT0 : GL_BACK);
    gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, plate->framebuffer);
    gl::BlitFramebuffer(0, 0, width, height, 0, upsideDown ? h : 0, w, upsideDown ? 0 : h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    gl::BindFramebuffer(GL_FRAMEBUFFER, plate->framebuffer);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, plate->buffer);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    plate->age = 0;
    plate->got = std::move(got);
}

void Photographer::update() {
    if (std::none_of(mPlates.begin(), mPlates.end(), [](const auto& plate) { return static_cast<bool>(plate->got); })) return;
    std::vector<std::pair<Got, Photo>> ready;
    {
        const KeptGlState kept;
        for (auto& plate : mPlates) {
            if (!plate->got || ++plate->age < kDelay) continue;
            std::vector<unsigned char> raw(static_cast<std::size_t>(plate->width) * plate->height * 4);
            gl::BindBuffer(GL_PIXEL_PACK_BUFFER, plate->buffer);
            gl::GetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, static_cast<GLsizeiptr>(raw.size()), raw.data());
            gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
            Photo photo{plate->width, plate->height, std::vector<unsigned char>(raw.size() / 4 * 3)};
            for (std::size_t i = 0; i < raw.size() / 4; ++i) std::copy_n(&raw[i * 4], 3, &photo.pixels[i * 3]);
            ready.emplace_back(std::exchange(plate->got, nullptr), std::move(photo));
        }
    }
    for (auto& [got, photo] : ready) got(std::move(photo));       // après : la réponse peut demander une autre photo
}

bool Photographer::wantsShow() const { return std::any_of(mAsked.begin(), mAsked.end(), [](const Asked& one) { return !one.window; }); }

void Photographer::showDrawn(StudioEngine& engine) {
    if (!wantsShow()) return;
    std::vector<Got> without;
    {
        const KeptGlState kept;
        const auto image = engine.getShownImage();
        for (auto it = mAsked.begin(); it != mAsked.end();) {
            if (it->window) { ++it; continue; }
            if (image) {
                if (!mSource) gl::GenFramebuffers(1, &mSource);
                gl::BindFramebuffer(GL_FRAMEBUFFER, mSource);
                gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl::idOf(image), 0);
                take(mSource, static_cast<int>(image->getWidth()), static_cast<int>(image->getHeight()), it->width, false, std::move(it->got));
            } else without.push_back(std::move(it->got));
            it = mAsked.erase(it);
        }
    }
    for (auto& got : without) got(Photo{});
}

void Photographer::windowDrawn(int width, int height) {
    for (auto it = mAsked.begin(); it != mAsked.end();) {
        if (!it->window) { ++it; continue; }
        const KeptGlState kept;
        take(0, width, height, it->width, true, std::move(it->got));
        it = mAsked.erase(it);
    }
}

std::future<bool> Photographer::write(Photo photo, std::filesystem::path file) {
    return std::async(std::launch::async, [photo = std::move(photo), file = std::move(file)]() mutable {
        try {
            if (photo.pixels.empty()) return false;
            Ogre::Image image;
            image.loadDynamicImage(photo.pixels.data(), photo.width, photo.height, 1, Ogre::PF_BYTE_RGB);
            image.save(file.string());
            return true;
        } catch (const std::exception&) {
            return false;
        }
    });
}

Sight Sight::of(const Photographer::Photo& photo) {
    Sight sight;
    const std::size_t total = photo.pixels.size() / 3;
    if (!total) return sight;
    std::unordered_map<unsigned, std::size_t> colours;
    double sum = 0.0;
    std::size_t lit = 0, burnt = 0;
    for (std::size_t i = 0; i < total; ++i) {
        const unsigned char* p = &photo.pixels[i * 3];
        sum += (p[0] + p[1] + p[2]) / 3.0;
        lit += std::max({p[0], p[1], p[2]}) > 12;
        burnt += std::min({p[0], p[1], p[2]}) > 250;
        ++colours[(p[0] / 32u << 6) | (p[1] / 32u << 3) | p[2] / 32u];
    }
    sight.brightness = sum / static_cast<double>(total);
    sight.lit = static_cast<double>(lit) / static_cast<double>(total);
    sight.burnt = static_cast<double>(burnt) / static_cast<double>(total);
    sight.colours = static_cast<int>(std::count_if(colours.begin(), colours.end(), [&](const auto& one) { return one.second * 200 > total; }));
    return sight;
}

double Sight::change(const Photographer::Photo& a, const Photographer::Photo& b) {
    if (a.pixels.empty() || a.pixels.size() != b.pixels.size()) return 255.0;
    double sum = 0.0;
    for (std::size_t i = 0; i < a.pixels.size(); ++i) sum += std::abs(static_cast<int>(a.pixels[i]) - static_cast<int>(b.pixels[i]));
    return sum / static_cast<double>(a.pixels.size());
}

} // namespace bbfx::assistant
