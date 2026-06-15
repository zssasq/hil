/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/network/interface/binary_serializer_client.h>
#include <aimotive/simulator/sensors/common/interface/sensor_proxy_base.h>

#include <example/arbitration/minimal_arbitration/interface/minimal_arbitration_messages.h>

namespace example::arbitration::minimal_arbitration::interface {

/// @brief Minimal arbitration plugin proxy
class MinimalArbitrationProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    /// @brief Global library name
    static constexpr const char* LIBRARY = g_library_name;

public:
    ///
    /// @brief
    ///     Constructor for creating the plugin
    ///
    /// @param [in] ego_vehicle The ego vehicle, arbitration plugin will be attached
    /// @param [in] name Name of the plugin
    /// @param [in] library_name Name of the library
    ///
    MinimalArbitrationProxy(aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle, std::string name, std::string library_name = LIBRARY)
        : SensorProxyBase{ true, ego_vehicle, std::move(name), library_name }
    {
        auto init_response = m_serializer.Request(InitRequest{});
        if (!init_response.m_error_message.empty())
        {
            throw aim::sim::AimSimException{ init_response.m_error_message };
        }
    }
};

}
