#include "SmallPicture.h"
#include "../core/KeptGlState.h"
#include "../core/Meter.h"
#include "../core/PrimitiveNodes.h"

#include <algorithm>
#include <utility>

namespace bbfx {

void SmallPicture::ask(const Ogre::TexturePtr& picture, int width, int height, bool seeThrough, float soft) {
    if (!picture || picture->getTextureType() != Ogre::TEX_TYPE_2D) return;
    const auto* time = RootTimeNode::instance();
    const bool now = time && time->getFixedStep() > 0.0f;
    auto& trip = mTrips[mNext];
    if (!now && trip.pending) return;                   // trois lectures en route : la carte est en retard, celle-ci passe

    const KeptGlState kept;
    gl::load();
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    const auto wide = static_cast<int>(picture->getWidth()), high = static_cast<int>(picture->getHeight());
    const float aspect = static_cast<float>(wide) / static_cast<float>(high);
    // Une lecture entre quatre points en fait la moyenne : une pour deux points de l'image suffit, et il n'en faut pas moins : un détail
    // fin sauté allumerait ou éteindrait tout le parc. En tout, le quart des points de l'image, quel que soit le nombre de cases.
    const auto reads = [](int from, int to) { return static_cast<float>(std::max((from + 2 * to - 1) / (2 * to), 1)); };
    mSmall.ensure(width, height, GL_RGBA8);
    gl::drawInto(mSmall);
    if (!mReduce.use()) return;
    mReduce.read("pictureTex", gl::idOf(picture)).set("see_through", seeThrough ? 1.0f : 0.0f)
        .set("cells", Ogre::Vector4(static_cast<float>(width), static_cast<float>(height), reads(wide, width), reads(high, height)));
    gl::drawScreen();
    if (soft > 0.0f && mSoften.use()) {
        const float reach = 0.35f * soft * soft + 0.02f * soft;
        mSoft.ensure(width, height, GL_RGBA8);
        gl::drawInto(mSoft);
        mSoften.read("pictureTex", mSmall.id()).set("reach", aspect > 1.0f ? reach / aspect : reach, aspect > 1.0f ? reach : reach * aspect);
        gl::drawScreen();
    }

    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    if (now) {
        forget();
        arrive(width, height, aspect);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, mPoints.data());
        return;
    }
    if (!trip.buffer) {
        gl::GenBuffers(1, &trip.buffer);
        gl::GenQueries(1, &trip.watch);
    }
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, trip.buffer);
    if (trip.width != width || trip.height != height) gl::BufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(width) * height * 4, nullptr, GL_STREAM_READ);
    Meter::instance().readBack(width, height, GL_RGBA, GL_UNSIGNED_BYTE);
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    gl::QueryCounter(trip.watch, GL_TIMESTAMP);         // passée, la lecture est faite
    trip.width = width;
    trip.height = height;
    trip.aspect = aspect;
    trip.pending = true;
    mNext = (mNext + 1) % mTrips.size();
}

bool SmallPicture::collect() {
    const Trip* last = nullptr;
    for (std::size_t i = 0; i < mTrips.size(); ++i) {   // de la plus ancienne à la plus récente
        auto& trip = mTrips[(mNext + i) % mTrips.size()];
        if (!trip.pending) continue;
        GLuint ready = 0;
        gl::GetQueryObjectuiv(trip.watch, GL_QUERY_RESULT_AVAILABLE, &ready);
        if (!ready) break;
        trip.pending = false;
        last = &trip;
    }
    if (last) {
        arrive(last->width, last->height, last->aspect);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, last->buffer);
        gl::GetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, static_cast<GLsizeiptr>(mPoints.size()), mPoints.data());
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    }
    return std::exchange(mFresh, false);
}

void SmallPicture::arrive(int width, int height, float aspect) {
    mPoints.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4);
    mWidth = width;
    mHeight = height;
    mAspect = aspect;
    mFresh = true;
}

std::vector<std::uint8_t> SmallPicture::getColors() const {
    std::vector<std::uint8_t> colors(mPoints.size() / 4 * 3);
    for (std::size_t i = 0; i < mPoints.size() / 4; ++i) std::copy_n(mPoints.data() + i * 4, 3, colors.data() + i * 3);
    return colors;
}

void SmallPicture::forget() {
    for (auto& trip : mTrips) trip.pending = false;
    mPoints.clear();
    mFresh = false;
}

void SmallPicture::release() {
    forget();
    for (auto& trip : mTrips) {
        if (trip.buffer) gl::DeleteBuffers(1, &trip.buffer);
        if (trip.watch) gl::DeleteQueries(1, &trip.watch);
        trip = {};
    }
    mSmall.release();
    mSoft.release();
    mReduce.release();
    mSoften.release();
}

} // namespace bbfx
