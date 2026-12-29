#include "Cards.h"

#include <algorithm>

namespace bbfx::assistant {

int Cards::ask(Card card, std::shared_ptr<bool> dropped, Then then) {
    card.id = ++mLast;
    mWaiting.push_back({std::move(card), std::move(dropped), std::move(then), Clock::now() + patience});
    if (asked) asked(mWaiting.back().card);
    return mLast;
}

void Cards::answer(int id, Answer given) {
    const auto it = std::find_if(mWaiting.begin(), mWaiting.end(), [&](const Waiting& one) { return one.card.id == id; });
    if (it == mWaiting.end()) return;
    const auto then = std::move(it->then);
    const Card card = std::move(it->card);
    mWaiting.erase(it);         // avant : la suite peut demander une autre carte
    if (answered) answered(card, given);
    then(given);
}

void Cards::refuseAll(const std::string& conversation) {
    std::vector<int> ids;
    for (const auto& one : mWaiting)
        if (one.card.conversation == conversation) ids.push_back(one.card.id);
    for (const int id : ids) answer(id, Answer::Refused);
}

void Cards::update() {
    std::erase_if(mWaiting, [this](const Waiting& one) {
        if (!one.dropped || !*one.dropped) return false;
        if (answered) answered(one.card, Answer::Expired);
        return true;
    });
    std::vector<int> late;
    for (const auto& one : mWaiting)
        if (Clock::now() >= one.until) late.push_back(one.card.id);
    for (const int id : late) answer(id, Answer::Expired);
}

std::vector<const Card*> Cards::list() const {
    std::vector<const Card*> all;
    for (const auto& one : mWaiting) all.push_back(&one.card);
    return all;
}

const Card* Cards::find(int id) const {
    for (const auto& one : mWaiting)
        if (one.card.id == id) return &one.card;
    return nullptr;
}

double Cards::timeLeft(int id) const {
    for (const auto& one : mWaiting)
        if (one.card.id == id) return std::max(0.0, std::chrono::duration<double>(one.until - Clock::now()).count());
    return 0.0;
}

} // namespace bbfx::assistant
