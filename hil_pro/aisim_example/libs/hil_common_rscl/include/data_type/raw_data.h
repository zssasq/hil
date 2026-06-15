#pragma once

#include <string>
#include "data_type/data_config.h"

namespace hil {
namespace common {

struct RawData {
    explicit RawData(const DataConfig<RawData>& config)
        : is_malloc(config.length > 0) {
        if (config.length > 0) {
            data = new uint8_t[config.length];
        } else {
            data = nullptr;
        }
        cap_len = 0;
        time_ns = 0;
    }
    RawData(const RawData&) = delete;

    ~RawData() {
        if (is_malloc) {
            delete[] data;
            data = nullptr;
        }
    }

    uint8_t* data;
    uint32_t cap_len;
    uint64_t time_ns;
    // Message start epoll time, in nanoseconds
    uint64_t request_ns{0};
    // Message get time, in nanoseconds
    uint64_t   response_ns{0};
    const bool is_malloc = false;
};

struct TopicRawData {
    std::string topic;
    RawData     data;
    explicit TopicRawData(const DataConfig<TopicRawData>& config)
        : data(static_cast<const DataConfig<RawData>&>(config)) {}

    TopicRawData(const TopicRawData&) = delete;
};

}  // namespace common
}  // namespace hil
