/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/sensors/common/interface/sensor_proxy_base.h>
#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_messages.h>

namespace example::sensors::custom_lidar::interface {

///
/// @brief
///     Client side object for the Custom Lidar sensor.
///
/// @sa
///     LidarMessage, CustomLidarSensor
///
class CustomLidarSensorProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    static constexpr const char* LIBRARY = EXAMPLE_TOOLCHAIN_NAME "/custom_lidar@" EXAMPLE_TOOLCHAIN_VERSION;

    ///
    /// @brief
    ///     Constructor for creating the sensor
    ///
    /// @param [in] ego_vehicle The ego vehicle, where the sensor will be attached
    /// @param [in] name Name of the sensor.
    /// @param [in] callback This function is called upon new sensor data arrives.
    /// @param [in] config Configuration of the sensor that is sent to the server side upon init.
    ///
    CustomLidarSensorProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        std::function<void(aim::sim::sensors::lidar::interface::LidarMessage)> callback,
        std::optional<aim::sim::sensors::lidar::interface::Config> config = {},
        std::string library_name = LIBRARY)
        : aim::sim::sensors::common::interface::SensorProxyBase{ config.has_value(), ego_vehicle, std::move(name), library_name }
    {
        auto resp = m_serializer.Request(aim::sim::sensors::lidar::interface::InitRequest{ std::move(config) });
        if (!resp.m_error_message.empty())
        {
            throw aim::sim::AimSimException(resp.m_error_message);
        }

        m_serializer.SubscribeToNotification(std::move(callback));
        m_serializer.Subscribe(aim::sim::utils::simulation_components::interface::SubscribeRequest{});
    }

    aim::sim::sensors::lidar::interface::Config GetConfig()
    {
        return m_serializer.Request(aim::sim::sensors::lidar::interface::GetConfigRequest{}).m_config;
    }
};

}
