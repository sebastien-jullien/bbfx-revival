#include "NoiseTextureNode.h"
#include "../core/KeptGlState.h"
#include "../core/NodeSettings.h"

#include <algorithm>
#include <iterator>

namespace bbfx {

static const std::vector<std::string> kTypes = {"perlin", "worley", "simplex", "voronoi"};

NoiseTextureNode::NoiseTextureNode(const std::string& name) : AnimationNode(name) {
    static int sCounter = 0;
    mTexName = "NoiseTexture/" + std::to_string(++sCounter) + "/" + getName();
    NodeSettings(*this, mSpec)
        .choice("noise_type", "Type", "perlin", kTypes)
        .count("resolution", "Resolution", 256, 64, 2048)
        .number("scale", "Scale", 4.0f, 0.1f, 32.0f)
        .count("octaves", "Octaves", 4, 1, 8)
        .count("seed", "Seed", 0, 0, 100000)
        .number("lacunarity", "Lacunarity", 2.0f, 1.0f, 4.0f, "How much finer each octave is")
        .number("persistence", "Persistence", 0.5f, 0.1f, 0.9f, "How much fainter each octave is");
    ParamDef out;
    out.name = "texture_out"; out.label = "Texture (out)"; out.type = ParamType::STRING;
    out.stringVal = mTexName; out.readOnly = true; out.tooltip = "The noise, for the nodes linked to this one.";
    mSpec.addParam(out);
    setParamSpec(&mSpec);
    mTex.ensure(mTexName, 256, 256);    // le nom annoncé existe tout de suite
    NodeSettings(*this, mSpec)
        .input("time_offset", 0.0f, "Moves the noise along: link the clock to make it live.")
        .input("displacement_x", 0.0f, "Slides the noise across.")
        .input("displacement_y", 0.0f, "Slides the noise down.");
    addOutput(new AnimationPort("texture_ready", 0.0f));
    setPortTooltip("texture_ready", "1 each time the noise is drawn again, 0 while it stays the same.");
}

NoiseTextureNode::~NoiseTextureNode() { cleanup(); }

void NoiseTextureNode::update() {
    const auto in = [this](const char* port) { return valueOf(*this, port); };
    const auto type = std::find(kTypes.begin(), kTypes.end(), mSpec.getParam("noise_type")->stringVal);
    mNoiseType = type == kTypes.end() ? NoiseType::Perlin : static_cast<NoiseType>(std::distance(kTypes.begin(), type));
    const int size = std::clamp(mSpec.getParam("resolution")->intVal, 64, 2048);
    const std::array<float, 10> wanted = {
        static_cast<float>(mNoiseType), static_cast<float>(std::clamp(mSpec.getParam("octaves")->intVal, 1, 8)),
        std::clamp(in("lacunarity"), 1.0f, 4.0f), std::clamp(in("persistence"), 0.1f, 0.9f),
        in("scale"), in("displacement_x"), in("displacement_y"), in("time_offset"),
        static_cast<float>(mSpec.getParam("seed")->intVal), static_cast<float>(size)};
    bool drawn = false;
    if (mTex.ensure(mTexName, size, size) || mFresh || wanted != mDrawn) {
        const KeptGlState kept;
        gl::drawInto(gl::idOf(mTex.get()), size, size);
        if (mProgram.use()) {
            mProgram.set("layers", Ogre::Vector4(wanted[0], wanted[1], wanted[2], wanted[3]))
                .set("field", Ogre::Vector4(wanted[4], wanted[5], wanted[6], wanted[7])).set("seed", mSpec.getParam("seed")->intVal);
            gl::drawScreen();
            drawn = true;
        }
        mFresh = false;
        mDrawn = wanted;
    }
    mOutputs.at("texture_ready")->setValue(drawn ? 1.0f : 0.0f);
}

void NoiseTextureNode::cleanup() {
    mTex.release();
    mProgram.release();
    mFresh = true;
}

} // namespace bbfx
