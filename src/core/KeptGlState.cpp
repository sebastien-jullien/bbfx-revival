#include "KeptGlState.h"
#include "Gl.h"

#include <iterator>

namespace bbfx {

static constexpr GLenum kSwitches[] = {GL_DEPTH_TEST, GL_STENCIL_TEST, GL_BLEND, GL_CULL_FACE, GL_SCISSOR_TEST};

KeptGlState::KeptGlState() {
    gl::load();
    glGetIntegerv(0x8CA6 /*GL_DRAW_FRAMEBUFFER_BINDING*/, &mFramebuffer);
    glGetIntegerv(0x8B8D /*GL_CURRENT_PROGRAM*/, &mProgram);
    glGetIntegerv(0x85B5 /*GL_VERTEX_ARRAY_BINDING*/, &mVertexArray);
    glGetIntegerv(0x8894 /*GL_ARRAY_BUFFER_BINDING*/, &mArrayBuffer);
    glGetIntegerv(0x84E0 /*GL_ACTIVE_TEXTURE*/, &mActiveUnit);
    for (int unit = kUnits - 1; unit >= 0; --unit) {
        gl::ActiveTexture(0x84C0 /*GL_TEXTURE0*/ + unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &mTextures[unit]);
        glGetIntegerv(0x8919 /*GL_SAMPLER_BINDING*/, &mSamplers[unit]);
    }
    glGetIntegerv(GL_VIEWPORT, mViewport);
    gl::drawnBefore(mViewport[2], mViewport[3]);
    glGetIntegerv(GL_POLYGON_MODE, mPolygonMode);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &mDepthMask);
    glGetBooleanv(GL_COLOR_WRITEMASK, mColorMask);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, mClearColor);
    for (std::size_t i = 0; i < std::size(kSwitches); ++i) {
        mSwitches[i] = glIsEnabled(kSwitches[i]);
        glDisable(kSwitches[i]);
    }
    gl::BindSampler(0, 0);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_FALSE);
}

KeptGlState::~KeptGlState() {
    for (std::size_t i = 0; i < std::size(kSwitches); ++i)
        if (mSwitches[i]) glEnable(kSwitches[i]);
    glClearColor(mClearColor[0], mClearColor[1], mClearColor[2], mClearColor[3]);
    glColorMask(mColorMask[0], mColorMask[1], mColorMask[2], mColorMask[3]);
    glDepthMask(mDepthMask);
    glPolygonMode(GL_FRONT_AND_BACK, static_cast<GLenum>(mPolygonMode[0]));
    glViewport(mViewport[0], mViewport[1], mViewport[2], mViewport[3]);
    for (int unit = 0; unit < kUnits; ++unit) {
        gl::ActiveTexture(0x84C0 /*GL_TEXTURE0*/ + unit);
        gl::BindSampler(unit, static_cast<unsigned int>(mSamplers[unit]));
        glBindTexture(GL_TEXTURE_2D, static_cast<unsigned int>(mTextures[unit]));
    }
    gl::ActiveTexture(static_cast<unsigned int>(mActiveUnit));
    gl::BindBuffer(0x8892 /*GL_ARRAY_BUFFER*/, static_cast<unsigned int>(mArrayBuffer));
    gl::BindVertexArray(static_cast<unsigned int>(mVertexArray));
    gl::UseProgram(static_cast<unsigned int>(mProgram));
    gl::BindFramebuffer(0x8D40 /*GL_FRAMEBUFFER*/, static_cast<unsigned int>(mFramebuffer));
}

} // namespace bbfx
