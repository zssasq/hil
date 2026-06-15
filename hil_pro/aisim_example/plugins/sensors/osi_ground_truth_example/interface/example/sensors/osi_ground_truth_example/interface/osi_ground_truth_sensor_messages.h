/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/utils/memutils/interface/double_end_buffer.h>

#include <aimotive/simulator/utils/time/interface/time.h>
#include <aimotive/simulator/utils/enum_helper/interface/aim_sim_smart_enum.h>

#include <aimotive/simulator/network/interface/message_templates.h>
#include <aimotive/simulator/utils/api_types/interface/primitive_compound_type_serializers.h>

#include <aimotive/simulator/utils/nlohmann_serializers/interface/builtin_type_serializers.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>

#include <aimotive/simulator/utils/schemas/schemas.h>

#include <cstdint>
#include <string>
#include <vector>

namespace example::sensors::osi_ground_truth::interface {

#define PLUGIN_NAME EXAMPLE_TOOLCHAIN_NAME "/osi_ground_truth_example@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = PLUGIN_NAME;

///
/// @brief
///     Types of OSI GT network messages
///
enum class MessageID : std::uint32_t
{
    INIT,        ///< Initialization message
    GET_CONFIG,  ///< Get the config
    CAPTURE      ///< New OSI GT sensor data
};

AIM_SIM_SMART_ENUM(MessageID, MessageID::INIT, MessageID::GET_CONFIG, MessageID::CAPTURE)

///
/// @brief
///     Sensor configuration parameters.
///
struct Config
{
    std::vector<aim::sim::time::Duration> update_intervals;  ///< [us] Time values indicating how often the sensor should be captured.
    aim::sim::time::Duration offset{ 0 };                    ///< [us] A time offset with that the capture is moved in each step
    std::string address = "127.0.0.1";                       ///< Address of the target UDP socket.
    std::string port = "1234";                               ///< Port of the target UDP socket.
};

CREATE_SCHEMA(
    Config,
    "example/sensors/osi_ground_truth/interface/Config",
    "Sensor configuration parameters",
    (update_intervals, "[us] Time values indicating how often the sensor should be captured.", aim::sim::schemas::required()),
    (offset, "[us] A time offset with that the capture is moved in each step"),
    (address, "Address of the target UDP socket."),
    (port, "Port of the target UDP socket."))


AIM_SIM_GENERATE_SERIALIZER(Config, update_intervals, offset, address, port)

///
/// @brief
///     Struct for holding the parameters of the answer for a MessageID::INIT request.
///
struct InitResponse
{
    DEFINE_RESPONSE(MessageID::INIT)

    std::string m_error_message;  ///< Error message indicating the reason of a failed initialization.
};

///
/// @brief
///     Struct for holding the parameters of a MessageID::INIT request.
///
struct InitRequest
{
    DEFINE_REQUEST(InitResponse)

    std::optional<Config> m_config;  ///< Configuration data for the sensor initialization.
};

AIM_SIM_GENERATE_SERIALIZER(InitRequest, m_config)
AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)

///
/// \brief The GetConfigResponse struct is the answer of GetConfigRequest, with the config
///
struct GetConfigResponse
{
    DEFINE_RESPONSE(MessageID::GET_CONFIG)

    Config m_config;  ///< the config
};

///
/// \brief The GetConfigRequest struct for getting config from server
///
struct GetConfigRequest
{
    DEFINE_REQUEST(GetConfigResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(GetConfigRequest)
AIM_SIM_GENERATE_SERIALIZER(GetConfigResponse, m_config)

struct SensorCapture
{
    DEFINE_SUBSCRIBE(MessageID::CAPTURE);

    std::string m_vehicle_name;            ///< Name of the vehicle that holds the sensor.
    std::string m_name;                    ///< Name of the sensor that created the message.
    aim::sim::time::Duration m_timestamp;  ///< Creation timestamp of the message (microseconds from the start of the simulation).
    std::size_t m_sequence_number;         ///< Sequence number of the message.

    std::string m_gt;  ///< The ground truth data serialized by standard OSI serializer as a string
};

AIM_SIM_GENERATE_SERIALIZER(SensorCapture, m_vehicle_name, m_name, m_timestamp, m_sequence_number, m_gt)
}
