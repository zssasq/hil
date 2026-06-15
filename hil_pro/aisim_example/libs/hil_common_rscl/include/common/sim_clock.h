#pragma once

#include <chrono>

namespace hil {
namespace common {

class SimClock {
 public:
    SimClock()  = default;
    ~SimClock() = default;

    uint64_t Tick(uint32_t fps);
    uint64_t BusyTick(uint32_t fps);

 private:
    std::chrono::high_resolution_clock::time_point last_;
};

}  // namespace common

}  // namespace hil
