#include "LaidPicture.h"

#include <OgreTextureManager.h>

#include <algorithm>
#include <cmath>

namespace bbfx {

void LaidPicture::on(const OwnMatter& matter) const {
    const auto whole = bounds.isFinite() ? bounds.getSize() : Ogre::Vector3(1.0f);
    const float wide = size > 0.0f ? size : std::max({whole.x, whole.y, whole.z, 0.01f});
    auto& material = *matter.get();
    matter::set(material, "laid", {place == "projected" ? 1.0f : place == "wrapped" ? 2.0f : 0.0f, wide, 0.0f, 0.0f});
    matter::set(material, "tiles", {repeat, repeat, 0.0f, 0.0f});
    if (place != "projected") return;

    // Du monde vers l'image : vue de face, ou depuis le projecteur relié. L'image garde ses proportions.
    const auto texture = Ogre::TextureManager::getSingleton().getByName(picture, Ogre::RGN_AUTODETECT);
    const float shape = texture && texture->getHeight() ? static_cast<float>(texture->getWidth()) / static_cast<float>(texture->getHeight()) : 1.0f;
    const auto middle = bounds.isFinite() ? bounds.getCenter() : Ogre::Vector3::ZERO;
    Ogre::Matrix4 to = Ogre::Matrix4::ZERO;
    const auto row = [&to](int line, const Ogre::Vector3& way, float rest) { for (int i = 0; i < 3; ++i) to[line][i] = way[i]; to[line][3] = rest; };
    if (from && (*from - middle).length() > 0.01f) {
        auto ahead = middle - *from;
        const float distance = ahead.normalise(), open = distance / wide;
        auto right = ahead.crossProduct(std::abs(ahead.y) > 0.99f ? Ogre::Vector3::UNIT_Z : Ogre::Vector3::UNIT_Y);
        right.normalise();
        const auto up = right.crossProduct(ahead);
        const auto across = right * open + ahead * 0.5f, down = up * -open * shape + ahead * 0.5f;
        row(0, across, -across.dotProduct(*from));
        row(1, down, -down.dotProduct(*from));
        row(3, ahead, -ahead.dotProduct(*from));
    } else {
        row(0, Ogre::Vector3(1.0f / wide, 0.0f, 0.0f), 0.5f - middle.x / wide);
        row(1, Ogre::Vector3(0.0f, -shape / wide, 0.0f), 0.5f + middle.y * shape / wide);
        to[3][3] = 1.0f;
    }
    matter.pass()->getFragmentProgramParameters()->setNamedConstant("laidFrom", to);
}

} // namespace bbfx
