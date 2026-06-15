/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_messages.h>
#include <aimotive/simulator/network/interface/binary_serializer_client.h>
#include <aimotive/simulator/sensors/common/interface/sensor_proxy_base.h>

#include <functional>
#include <memory>
#include <string>


namespace example::sensors::osi_ground_truth::interface {

class OSIGroundTruthProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    using Callback = std::function<void(SensorCapture)>;
    using Serializer = aim::sim::network::BinarySerializerClient;

    static constexpr auto LIBRARY = g_library_name;

    ///
    /// @brief
    ///     Constructor for creating the sensor
    ///
    /// @param [in] ego_vehicle The ego vehicle, where the sensor will be attached
    /// @param [in] name Name of the sensor.
    /// @param [in] osi_ground_truth_callback This function is called upon new sensor data arrives.
    /// @param [in] config Configuration of the sensor that is sent to the server side upon init.
    ///
    OSIGroundTruthProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        Callback osi_ground_truth_callback,
        std::optional<Config> config = {},
        std::string library_name = LIBRARY)
        : SensorProxyBase{ config.has_value(), ego_vehicle, std::move(name), library_name }
    {
        const auto init_response = m_serializer.Request(InitRequest{ std::move(config) });

        if (!init_response.m_error_message.empty())
        {
            throw aim::sim::AimSimException(init_response.m_error_message);
        }

        m_serializer.SubscribeToNotification(std::move(osi_ground_truth_callback));
        m_serializer.Subscribe(aim::sim::utils::simulation_components::interface::SubscribeRequest{});
    }

    Config GetConfig()
    {
        return m_serializer.Request(GetConfigRequest{}).m_config;
    }
};

}  // namespace example::sensors::osi_ground_truth::interface
