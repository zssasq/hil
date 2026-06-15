#pragma once

#include "data_type/base.h"

namespace hil {
namespace common {

enum class DriverType : uint8_t { UNKNOWN, IPC, Socket, Can, Serial };

enum class SensorType : uint8_t { UNKNOWN };

struct DriverInterFace {
    std::string sensor_name{"unknown"};
    DriverType  driver_type{DriverType::UNKNOWN};
    SensorType  sensor_type{SensorType::UNKNOWN};
    std::string sender_type{"unknown"};

    std::any param;
};

struct SocketDriverParam {
    std::string ip{""};
    uint64_t    port{0};
    uint64_t    data_size{0};
};

}  // namespace common
}  // namespace hil