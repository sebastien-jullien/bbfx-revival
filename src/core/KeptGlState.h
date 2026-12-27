#pragma once

namespace bbfx {

/// Dessiner soi-même (sortie, interface) change l'état de la carte graphique. OGRE garde le sien
/// en mémoire et ne le réécrit pas : sans cette remise en place, une scène à un seul matériau
/// disparaît, ou se dessine dans la fenêtre au lieu de sa texture.
class KeptGlState {
public:
    KeptGlState();
    ~KeptGlState();
    KeptGlState(const KeptGlState&) = delete;
    KeptGlState& operator=(const KeptGlState&) = delete;

private:
    static constexpr int kSwitchCount = 5;
    static constexpr int kUnits = 6;                // places de texture que nos programmes emploient
    int mFramebuffer = 0, mProgram = 0, mVertexArray = 0, mArrayBuffer = 0, mActiveUnit = 0, mTextures[kUnits] = {}, mSamplers[kUnits] = {};
    int mViewport[4] = {}, mPolygonMode[2] = {};
    unsigned char mDepthMask = 0, mColorMask[4] = {}, mSwitches[kSwitchCount] = {};
    float mClearColor[4] = {};
};

} // namespace bbfx
