#include "common/sim_clock.h"

#include <chrono>
#include <thread>

namespace hil {
namespace common {

uint64_t SimClock::Tick(uint32_t fps) {
    auto start = std::chrono::high_resolution_clock::now();
    auto elapsed =
        std::chrono::duration_cast<std::chrono::nanoseconds>(start - last_);
    uint64_t time_sleep    = 1000000000 / fps;
    auto     sleep_time_ns = std::chrono::nanoseconds(time_sleep) - elapsed;
    if (sleep_time_ns > std::chrono::nanoseconds(0)) {
        std::this_thread::sleep_for(sleep_time_ns);
    }
    auto end = std::chrono::high_resolution_clock::now();
    last_    = end;
    return std::chrono::duration_cast<std::chrono::nanoseconds>(end - start)
        .count();
}

uint64_t SimClock::BusyTick(uint32_t fps) {
    auto     start      = std::chrono::high_resolution_clock::now();
    uint64_t time_sleep = 1000000000 / fps;
    auto     target     = last_ + std::chrono::nanoseconds(time_sleep);
    uint64_t elapsed    = 0;
    while (true) {
        auto now = std::chrono::high_resolution_clock::now();
        if (now > target) {
            elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now - start)
                          .count();
            break;
        }
    }
    return elapsed;
}

}  // namespace common

}  // namespace hil
