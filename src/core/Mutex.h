#pragma once

#include <mutex>

namespace bbfx {

using Mutex = std::recursive_mutex;
using Lock = std::lock_guard<Mutex>;

} // namespace bbfx
