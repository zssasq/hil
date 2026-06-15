#pragma once
#include <string>
#include <chrono>

namespace hil {
namespace common {

std::string GetCurrentDir();

uint64_t GetCurrentTimeNs();

uint64_t GetTimeNs(std::chrono::_V2::system_clock::time_point time);

}  // namespace common
}  // namespace hil
