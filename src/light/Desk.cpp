#include "Desk.h"
#include "DmxSender.h"
#include "DmxUniverses.h"
#include "../core/Language.h"
#include "../core/PrimitiveNodes.h"

#include <atomic>
#include <cstdlib>
#include <string>

namespace bbfx::light {

static std::atomic<Desk::Reach>& reachNow() {
    static std::atomic<Desk::Reach> now = [] {
        const char* said = std::getenv("BBFX_DMX");
        const std::string word = said ? said : "";
        return word == "off" ? Desk::Reach::none : word == "local" ? Desk::Reach::local : Desk::Reach::all;
    }();
    return now;
}

Desk& Desk::instance() { static Desk one; return one; }

Desk::Reach Desk::reach() { return reachNow(); }
void Desk::setReach(Reach reach) { reachNow() = reach; }

void Desk::setSending(bool sending) {
    if (sending == mSending) return;
    mSending = sending;
    if (sending) return;
    DmxSender::instance().close();
    DmxUniverses::instance().letGo();
}

bool Desk::mayReach() const {
    const auto* time = RootTimeNode::instance();
    return reach() != Reach::none && !(time && time->getFixedStep() > 0.0f);
}

std::string Desk::whyClosed() const {
    if (reach() == Reach::none) return tr("The network of the lamps is off on this PC");
    return mSending ? std::string() : tr("Sending to the lamps is off: turn it on in Lights");
}

} // namespace bbfx::light
