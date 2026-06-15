#pragma once
#include "data_type/base.h"

namespace hil {
namespace common {

struct ZMQDriverConfig {
    int32_t     timeout_ms{-1};
    std::string ip;
    std::string port;
    uint32_t    data_length;
};
}  // namespace common
}  // namespace hil