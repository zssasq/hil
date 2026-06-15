#pragma once
#include <string>
#include <chrono>

namespace hil {
namespace common {

std::string GetCurrentDir();

uint64_t GetCurrentTimeNs();

uint64_t GetCurrentTimeMs();

uint64_t GetTimeNs(std::chrono::_V2::system_clock::time_point time);

inline uint16_t HashString(const std::string& str) {
    const int p          = 31;
    const int m          = 65521;
    int64_t   power_of_p = 1;
    int64_t   hash_val   = 0;
    for (size_t i = 0; i < str.length(); i++) {
        hash_val   = (hash_val + (str[i] - 'a' + 1) * power_of_p) % m;
        power_of_p = (power_of_p * p) % m;
    }
    return (hash_val % m + m) % m;
}

}  // namespace common
}  // namespace hil
