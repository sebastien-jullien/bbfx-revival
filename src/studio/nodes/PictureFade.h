#pragma once

#include "../../core/ParamSpec.h"
#include "../../fx/Picture.h"
#include "../../video/TextureCrossfader.h"

#include <OgreMaterialManager.h>
#include <OgreTexture.h>

#include <algorithm>
#include <memory>
#include <string>

namespace bbfx {

/// Le passage d'une image à la suivante, dessiné dans une image à part.
class PictureFade {
public:
    explicit PictureFade(std::string name) : mName(std::move(name)) {}

    /// Nom de l'image mélangée ; vide hors d'un passage, ou tant que l'une des deux manque.
    std::string between(const std::string& from, const std::string& to, float progress) {
        if (progress <= 0.0f || from.empty() || to.empty() || from == to) return {};
        const auto first = pictureTexture(from), second = pictureTexture(to);
        if (!first || !second) return {};
        if (!mFader) mFader = std::make_unique<TextureCrossfader>(mName, from, to);
        else if (from != mFrom || to != mTo) mFader->show(from, to);
        mFrom = from;
        mTo = to;
        mFader->crossfade(progress);
        if (!mPicture) mPicture = std::make_unique<MaterialPicture>(mName + "/picture");
        mPicture->draw(Ogre::MaterialManager::getSingleton().getByName(mName, Ogre::RGN_AUTODETECT),
                       std::max(first->getWidth(), second->getWidth()), std::max(first->getHeight(), second->getHeight()));
        return mPicture->getName();
    }

    void release() {
        if (mPicture) mPicture->release();
        mPicture.reset();
        mFader.reset();
    }

    /// Le choix du passage, le même pour les deux suites d'images.
    static ParamDef setting() {
        ParamDef def;
        def.name = "transition"; def.label = "Transition"; def.type = ParamType::ENUM;
        def.stringVal = "crossfade";
        def.choices = {"crossfade", "cut"};
        def.tooltip = "crossfade: each picture melts into the next. cut: the next one replaces it at the end of the time.";
        return def;
    }

private:
    std::string mName, mFrom, mTo;
    std::unique_ptr<TextureCrossfader> mFader;
    std::unique_ptr<MaterialPicture> mPicture;
};

} // namespace bbfx
