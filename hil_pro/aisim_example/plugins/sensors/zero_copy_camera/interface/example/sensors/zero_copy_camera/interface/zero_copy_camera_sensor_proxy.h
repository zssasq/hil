/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <string>

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/network/interface/socket_manager.h>
#include <aimotive/simulator/network/interface/binary_serializer_client.h>
#include <aimotive/simulator/sensors/common/interface/sensor_proxy_base.h>

#include <example/sensors/zero_copy_camera/interface/zero_copy_camera_sensor_messages.h>

namespace example::sensors::zero_copy_camera::interface {

///
/// @brief
///     Client side object for the camera sensor.
///
class ZeroCopyCameraSensorProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    static constexpr const char* LIBRARY = g_library_name;

    ///
    /// @brief
    ///     Constructor for creating the sensor
    ///
    /// Calls copy free subscription to camera sensor messages
    /// IMPORTANT! Custom convert_from function must be defined for that message type!
    ///
    /// @param [in] ego_vehicle The ego vehicle, where the sensor will be attached
    /// @param [in] name Name of the sensor.
    /// @param [in] callback This function is called upon new sensor data arrives.
    /// @param [in] config Configuration of the sensor that is sent to the server side upon init.
    ///
    ZeroCopyCameraSensorProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        std::function<void(ColorImageMessage)> callback,
        std::optional<Config> config = {},
        std::string library_name = LIBRARY)
        : SensorProxyBase{ config.has_value(), ego_vehicle, std::move(name), library_name }
    {
        auto resp = m_serializer.Request(InitRequest{ std::move(config) });
        if (!resp.m_error_message.empty())
        {
            throw aim::sim::AimSimException(resp.m_error_message);
        }

        m_serializer.SubscribeToNotificationZeroCopy(std::move(callback));  ///< Calling copy free subcribtion
        m_serializer.Subscribe(aim::sim::utils::simulation_components::interface::SubscribeRequest{});
    }

    Config GetConfig()
    {
        return m_serializer.Request(GetConfigRequest{}).m_config;
    }
};
}  // namespace example::sensors::simple_camera::interface
