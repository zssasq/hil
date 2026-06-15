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

#include <example/sensors/multi_message_camera/interface/multi_message_camera_sensor_messages.h>

namespace example::sensors::multi_message_camera::interface {

///
/// @brief
///     Client side object for the camera sensor.
///
class MultiMessageCameraSensorProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    static constexpr const char* LIBRARY = g_library_name;

    ///
    /// @brief
    ///     Constructor for creating the sensor
    ///
    /// Subscribes to the camera message types (which are contained in CameraMessageTypes)
    /// invidually via a helper function (SubscribeToNotifiction).
    ///
    /// @param [in] ego_vehicle The ego vehicle, where the sensor will be attached
    /// @param [in] name Name of the sensor.
    /// @param [in] callback This function is called upon new sensor data arrives.
    /// @param [in] config Configuration of the sensor that is sent to the server side upon init.
    ///
    MultiMessageCameraSensorProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        std::function<void(CameraMessageTypes)> callback,
        std::optional<Config> config = {},
        std::string library_name = LIBRARY)
        : SensorProxyBase{ config.has_value(), ego_vehicle, std::move(name), library_name }
    {
        auto resp = m_serializer.Request(InitRequest{ std::move(config) });
        if (!resp.m_error_message.empty())
        {
            throw aim::sim::AimSimException(resp.m_error_message);
        }

        SubscribeToNotifiction<ColorImageMessage>(callback);
        SubscribeToNotifiction<SegmentationImageMessage>(callback);
        m_serializer.Subscribe(aim::sim::utils::simulation_components::interface::SubscribeRequest{});
    }

    Config GetConfig()
    {
        return m_serializer.Request(GetConfigRequest{}).m_config;
    }

protected:
    template <class MessageType>
    void SubscribeToNotifiction(std::function<void(CameraMessageTypes)> callback)
    {
        std::function<void(MessageType)> t_callback = [=](MessageType msg) { callback(std::move(msg)); };
        m_serializer.SubscribeToNotification(t_callback);
    }
};

}  // namespace example::sensors::multi_message_camera::interface
