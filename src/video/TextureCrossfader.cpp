#include "TextureCrossfader.h"
#include "../core/LiveMaterial.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace bbfx {

TextureCrossfader::TextureCrossfader(const std::string& materialName,
                                     const std::string& tex1,
                                     const std::string& tex2)
{
    auto& materials = Ogre::MaterialManager::getSingleton();
    const auto model = materials.getByName("BBFx/Crossfade", Ogre::RGN_AUTODETECT);
    if (!model) throw std::runtime_error("the BBFx/Crossfade material is missing");
    mMaterial = copyMaterial(model, materialName);
    show(tex1, tex2);
    crossfade(0.0f);

    std::cout << "[crossfader] Created: " << materialName
              << " (" << tex1 << " / " << tex2 << ")" << std::endl;
}

TextureCrossfader::~TextureCrossfader() {
    if (auto* materials = Ogre::MaterialManager::getSingletonPtr(); materials && mMaterial) materials->remove(mMaterial);
}

void TextureCrossfader::show(const std::string& tex1, const std::string& tex2) {
    onEveryPass(*mMaterial, [&](Ogre::Pass& pass) {
        pass.getTextureUnitState(0)->setTextureName(tex1);
        pass.getTextureUnitState(1)->setTextureName(tex2);
    });
}

void TextureCrossfader::crossfade(float beta) {
    mBeta = std::clamp(beta, 0.0f, 1.0f);

    mMaterial->getTechnique(0)->getPass(0)->getFragmentProgramParameters()->setNamedConstant("beta", mBeta);
}

} // namespace bbfx
