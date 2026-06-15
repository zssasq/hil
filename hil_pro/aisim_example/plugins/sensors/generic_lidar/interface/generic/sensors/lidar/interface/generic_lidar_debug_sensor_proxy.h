#pragma once

#include <generic/sensors/lidar/interface/generic_lidar_sensor_proxy.h>

#include <functional>
#include <optional>
#include <string>

namespace generic::sensors::lidar::interface {

inline constexpr const char* g_debug_library_name = "generic_sensors_lidar_debug";

class GenericLidarDebugSensorProxy final : public GenericLidarSensorProxy
{
public:
    static constexpr const char* LIBRARY = g_debug_library_name;

    GenericLidarDebugSensorProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        std::function<void(SensorCaptureData)> callback,
        std::optional<Config> config = {},
        std::string library_name = LIBRARY)
        : GenericLidarSensorProxy(ego_vehicle, std::move(name), std::move(callback), std::move(config), std::move(library_name))
    {
    }
};

}  // namespace generic::sensors::lidar::interface
