#include "SpectrogramTextureNode.h"
#include "../audio/AudioAnalyzer.h"
#include "../audio/AudioCapture.h"
#include "../audio/kiss_fft.h"
#include "../core/Animator.h"
#include "../core/KeptGlState.h"
#include "../core/NodeSettings.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

static const std::vector<std::string> kScales = {"linear", "log", "mel"};
static const std::vector<std::string> kIntensities = {"linear", "log", "db"};
static const std::vector<std::string> kColors = {"grayscale", "viridis", "plasma", "magma"};

SpectrogramTextureNode::SpectrogramTextureNode(const std::string& name) : AnimationNode(name) {
    static int sCounter = 0;
    mTexName = "Spectrogram/" + std::to_string(++sCounter) + "/" + getName();
    NodeSettings(*this, mSpec)
        .count("width", "Width (frequency)", 256, 64, 1024)
        .count("height", "Height (history)", 128, 64, 1024)
        .choice("frequency_scale", "Frequency Scale", "log", kScales)
        .choice("intensity_scale", "Intensity Scale", "db", kIntensities)
        .choice("colormap", "Colormap", "grayscale", kColors);
    ParamDef out;
    out.name = "texture_out"; out.label = "Texture (out)"; out.type = ParamType::STRING;
    out.stringVal = mTexName; out.readOnly = true; out.tooltip = "The spectrum, for the nodes linked to this one.";
    mSpec.addParam(out);
    setParamSpec(&mSpec);
    mTex.ensure(mTexName, 256, 128);    // le nom annoncé existe tout de suite
    NodeSettings(*this, mSpec)
        .link("audio", "Link an AudioCaptureNode, or an AudioAnalyzerNode: the sound it listens to is shown.")
        .input("time_offset", 0.0f, "Without sound, moves the test pattern along.");
    addOutput(new AnimationPort("texture_ready", 0.0f));
    setPortTooltip("texture_ready", "1 while the picture is drawn.");
}

SpectrogramTextureNode::~SpectrogramTextureNode() { cleanup(); }

AudioCaptureNode* SpectrogramTextureNode::findAudio() {
    for (auto* source : Animator::instance()->getSourceNodes(getInputs().at("audio"))) {
        if (auto* audio = dynamic_cast<AudioCaptureNode*>(source)) return audio;
        if (const auto* analyzer = dynamic_cast<AudioAnalyzerNode*>(source))
            if (auto* audio = analyzer->findCapture()) return audio;
    }
    return nullptr;
}

/// Force de chaque fréquence, de la plus grave à la plus aiguë, en `count` valeurs de 0 à 1.
static std::vector<float> spectrumOf(const std::vector<float>& samples, int count) {
    std::vector<float> levels(count, 0.0f);
    std::size_t size = 1;
    while (size * 2 <= std::min<std::size_t>(samples.size(), 4096)) size *= 2;
    if (size < 2) return levels;
    std::vector<float> shaped(size);
    for (std::size_t i = 0; i < size; ++i)
        shaped[i] = samples[i] * (0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(i) / static_cast<float>(size - 1)));
    const auto lines = kiss_fft::magnitude_spectrum(shaped);
    const int known = static_cast<int>(lines.size());
    for (int i = 0; i < count; ++i) {
        const int from = std::clamp(i * known / count, 0, known - 1), to = std::clamp((i + 1) * known / count, from + 1, known);
        float sum = 0.0f;
        for (int k = from; k < to; ++k) sum += lines[k];
        levels[i] = std::clamp(sum / static_cast<float>(to - from) * 8.0f, 0.0f, 1.0f);
    }
    return levels;
}

/// Un signal d'essai : des graves qui battent, des aigus qui grésillent.
static std::vector<float> patternAt(float time, int count) {
    std::vector<float> levels(count);
    for (int i = 0; i < count; ++i) {
        const float high = static_cast<float>(i) / static_cast<float>(std::max(1, count - 1));
        const float bass = std::max(0.0f, std::sin(time * 2.0f + high * 12.0f) * (1.0f - high));
        const float noise = 0.5f * std::abs(std::sin(time * 5.7f + high * 31.7f));
        levels[i] = std::clamp(bass + noise * (0.3f + 0.7f * high), 0.0f, 1.0f);
    }
    return levels;
}

void SpectrogramTextureNode::update() {
    const int width = std::clamp(mSpec.getParam("width")->intVal, 64, 1024), height = std::clamp(mSpec.getParam("height")->intVal, 64, 1024);
    const auto placeOf = [this](const char* setting, const std::vector<std::string>& choices, int otherwise) {
        const auto at = std::find(choices.begin(), choices.end(), mSpec.getParam(setting)->stringVal);
        return at == choices.end() ? otherwise : static_cast<int>(at - choices.begin());
    };
    const int scale = placeOf("frequency_scale", kScales, 1), intensity = placeOf("intensity_scale", kIntensities, 2);
    mColormap = static_cast<Colormap>(placeOf("colormap", kColors, 0));

    const auto* audio = findAudio();
    const auto levels = audio ? spectrumOf(audio->getSamples(), height) : patternAt(getInputs().at("time_offset")->getValue(), height);

    mTex.ensure(mTexName, static_cast<unsigned>(width), static_cast<unsigned>(height));
    const KeptGlState kept;
    if (mLevels.ensure(width, height, GL_R32F, 1, GL_NEAREST)) mScrollOffset = 0;
    glBindTexture(GL_TEXTURE_2D, mLevels.id());
    glTexSubImage2D(GL_TEXTURE_2D, 0, mScrollOffset, 0, 1, height, GL_RED, GL_FLOAT, levels.data());
    gl::drawInto(gl::idOf(mTex.get()), width, height);
    if (mProgram.use()) {
        mProgram.read("levelsTex", mLevels.id()).set("newest", mScrollOffset).set("scale", scale).set("intensity", intensity).set("colors", static_cast<int>(mColormap));
        gl::drawScreen();
    }
    mScrollOffset = (mScrollOffset + 1) % width;
    getOutputs().at("texture_ready")->setValue(1.0f);
}

void SpectrogramTextureNode::cleanup() {
    mTex.release();
    mLevels.release();
    mProgram.release();
}

} // namespace bbfx
