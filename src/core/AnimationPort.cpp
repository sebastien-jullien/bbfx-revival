#include "AnimationPort.h"
#include "AnimationNode.h"
#include <cmath>

namespace bbfx {

AnimationPort::AnimationPort(const string& name, Ogre::Real value, bool multiLink)
    : mName(name), mValue(value), mStart(value), mPassed(value), mMultiLink(multiLink) {}

AnimationPort::~AnimationPort() = default;

AnimationNode* AnimationPort::getNode() const { return mNode; }
const string& AnimationPort::getName() const { return mName; }
const string& AnimationPort::getFullName() const { return mFullName; }
Ogre::Real AnimationPort::getValue() const { return mValue; }

void AnimationPort::setValue(Ogre::Real value) {
    // Un nombre impossible (division par zéro, racine d'un négatif) ferait disparaître tout ce qui le reçoit.
    if (std::isfinite(value)) {
        if (mInput && value != mValue) mNode->mTouched = true;
        mValue = value;
    } else if (mNode) mNode->refuseValue(*this);
}

} // namespace bbfx
