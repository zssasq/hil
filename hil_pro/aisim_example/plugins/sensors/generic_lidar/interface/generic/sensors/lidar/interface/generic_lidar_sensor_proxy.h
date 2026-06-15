#pragma once

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/sensors/common/interface/sensor_proxy_base.h>

#include <generic/sensors/lidar/interface/generic_lidar_sensor_messages.h>

#include <functional>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>

namespace generic::sensors::lidar::interface {

namespace detail {

inline std::string StripFileUriPrefixes(std::string uri)
{
    constexpr std::string_view k_file_prefix = "file://";
    if (uri.rfind(k_file_prefix, 0) == 0)
    {
        uri.erase(0, k_file_prefix.size());
    }

    // 兼容：把 calibrations:// 当作普通相对路径（自定义 sensor 不会自动按 config_path 展开）
    constexpr std::string_view k_calibrations_prefix = "calibrations://";
    if (uri.rfind(k_calibrations_prefix, 0) == 0)
    {
        uri.erase(0, k_calibrations_prefix.size());
    }

    return uri;
}

template <typename SchemaType>
SchemaType LoadSchemaJsonFromFile(const std::string& uri)
{
    const std::string file_path = StripFileUriPrefixes(uri);
    std::ifstream file_stream(file_path);
    if (!file_stream.is_open())
    {
        throw aim::sim::AimSimException("Cannot open scanning pattern file: " + file_path);
    }

    std::stringstream buffer;
    buffer << file_stream.rdbuf();
    auto parsed = nlohmann::json::parse(buffer.str());
    return aim::sim::schemas::FromJson<SchemaType>(parsed);
}

inline void EnsureScanningPatternLoaded(aim::sim::resources::lidar::config::interface::FlashLidarConfig& cfg)
{
    if (cfg.scanning_pattern_file.empty())
    {
        return;
    }
    if (!cfg.scanning_pattern_content.ScanningPattern.empty())
    {
        return;
    }

    cfg.scanning_pattern_content =
        LoadSchemaJsonFromFile<aim::sim::raytracers::lidar::ScanningPatternDesc>(cfg.scanning_pattern_file);
}

inline void EnsureVerticalScanningPatternLoaded(aim::sim::resources::lidar::config::interface::LidarConfig& cfg)
{
    if (cfg.vertical_scanning_pattern_file.empty())
    {
        return;
    }
    if (!cfg.vertical_scanning_pattern_content.VerticalScanningPattern.empty())
    {
        return;
    }

    cfg.vertical_scanning_pattern_content =
        LoadSchemaJsonFromFile<aim::sim::raytracers::lidar::VerticalScanningPatternDesc>(cfg.vertical_scanning_pattern_file);
}

inline void EnsurePatternContentLoaded(Config& config)
{
    if (auto* lidar_cfg = std::get_if<aim::sim::resources::lidar::config::interface::LidarConfig>(&config.lidar_config))
    {
        EnsureVerticalScanningPatternLoaded(*lidar_cfg);
    }
    else if (auto* flash_cfg = std::get_if<aim::sim::resources::lidar::config::interface::FlashLidarConfig>(&config.lidar_config))
    {
        EnsureScanningPatternLoaded(*flash_cfg);
    }
}

}  // namespace detail

class GenericLidarSensorProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    static constexpr const char* LIBRARY = g_library_name;

    GenericLidarSensorProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        std::function<void(SensorCaptureData)> callback,
        std::optional<Config> config = {},
        std::string library_name = LIBRARY)
        : SensorProxyBase{ config.has_value(), ego_vehicle, std::move(name), std::move(library_name) }
    {
        if (config)
        {
            detail::EnsurePatternContentLoaded(*config);
        }

        auto resp = m_serializer.Request(InitRequest{ std::move(config) });
        if (!resp.m_error_message.empty())
        {
            throw aim::sim::AimSimException(resp.m_error_message);
        }

        m_serializer.SubscribeToNotification(std::move(callback));
        m_serializer.Subscribe(aim::sim::utils::simulation_components::interface::SubscribeRequest{});
    }

    Config GetConfig()
    {
        return m_serializer.Request(GetConfigRequest{}).m_config;
    }
};

} // namespace generic::sensors::lidar::interface
