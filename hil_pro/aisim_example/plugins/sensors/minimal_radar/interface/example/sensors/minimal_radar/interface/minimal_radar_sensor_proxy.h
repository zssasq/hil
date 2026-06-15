/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <example/sensors/minimal_radar/interface/minimal_radar_messages.h>
#include <aimotive/simulator/network/interface/binary_serializer_client.h>
#include <aimotive/simulator/sensors/common/interface/sensor_proxy_base.h>

namespace example::sensors::minimal_radar::interface {

///
/// \brief
///     Client side Radar sensor object
///
/// \sa
///     RadarMessage
///
class MinimalRadarSensorProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    /// \brief Global library name for the sensor type
    static constexpr const char* LIBRARY = g_library_name;

    ///
    /// @brief
    ///     Constructor for creating the sensor
    ///
    /// @param [in] ego_vehicle The ego vehicle, where the sensor will be attached
    /// @param [in] name Name of the sensor.
    /// @param [in] callback This function is called upon new sensor data arrives.
    /// @param [in] config Configuration of the sensor that is sent to the server side upon init.
    /// @param [in] library_name Name of the library
    ///
    MinimalRadarSensorProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        std::function<void(RadarMessage)> callback,
        std::optional<Config> config = {},
        std::string library_name = LIBRARY)
        : SensorProxyBase{ config.has_value(), ego_vehicle, std::move(name), library_name }
    {
        auto response = m_serializer.Request(InitRequest{ std::move(config) });
        if (!response.m_error_message.empty())
        {
            throw aim::sim::AimSimException(response.m_error_message);
        }

        m_serializer.SubscribeToNotification(callback);
        m_serializer.Subscribe(aim::sim::utils::simulation_components::interface::SubscribeRequest{});
    }

    ///
    /// \brief GetConfig gets the config from the server side
    /// \return the config
    ///
    Config GetConfig()
    {
        return m_serializer.Request(GetConfigRequest{}).m_config;
    }
};

}  // namespace example::sensors::minimal_radar::interface
