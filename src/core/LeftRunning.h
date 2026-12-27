#pragma once

#include <chrono>
#include <future>
#include <utility>
#include <vector>

namespace bbfx {

template <typename T>
bool isOver(const std::future<T>& work) { return work.wait_for(std::chrono::seconds(0)) != std::future_status::timeout; }

/// Abandonne un travail confié à un autre fil. Il ne s'interrompt pas, et détruire son `std::future` attendrait
/// sa fin en arrêtant l'image : il finit de son côté, sans que personne ne l'attende.
template <typename T>
void leaveRunning(std::future<T>& work) {
    static std::vector<std::future<T>> sLeft;
    std::erase_if(sLeft, [](const auto& one) { return isOver(one); });
    if (work.valid() && !isOver(work)) sLeft.push_back(std::move(work));
    work = {};
}

} // namespace bbfx
