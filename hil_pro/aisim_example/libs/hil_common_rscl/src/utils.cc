#include "common/utils.h"

#include <unistd.h>

namespace hil {
namespace common {

std::string GetCurrentDir() {
#ifdef _WIN32
    std::string path = _getcwd(NULL, 0);
#else
    std::string path = getcwd(NULL, 0);
#endif

    std::string::size_type pos(0);
    while ((pos = path.find("\\", pos)) != std::string::npos) {
        path.replace(pos, 1, "/");
    }
    return path;
}

uint64_t GetCurrentTimeNs() {
    auto start_time = std::chrono::high_resolution_clock::now();
    auto duration   = std::chrono::duration_cast<std::chrono::nanoseconds>(
        start_time.time_since_epoch());
    return duration.count();
}

uint64_t GetCurrentTimeMs() {
    auto start_time = std::chrono::high_resolution_clock::now();
    auto duration   = std::chrono::duration_cast<std::chrono::milliseconds>(
        start_time.time_since_epoch());
    return duration.count();
}

uint64_t GetTimeNs(std::chrono::_V2::system_clock::time_point time) {
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(
        time.time_since_epoch());
    return duration.count();
}

}  // namespace common
}  // namespace hil
