/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/utils/enum_helper/interface/aim_sim_smart_enum.h>

#include <aimotive/simulator/sensors/common/interface/common_messages.h>
#include <aimotive/simulator/network/interface/message_templates.h>
#include <aimotive/simulator/utils/api_types/interface/primitive_compound_type_serializers.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/builtin_type_serializers.h>

#include <array>
#include <cstdint>

namespace example::sensors::minimal_capture::interface {

#define MINIMAL_CAPTURE_PLUGIN_ID EXAMPLE_TOOLCHAIN_NAME "/minimal_capture@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = MINIMAL_CAPTURE_PLUGIN_ID;

enum class MessageType : std::uint32_t
{
    INIT,  ///< Initialization message.
    SUBSCRIBE,
    GET_CONFIG,   ///< Getting config
    CAPTURE_DATA  ///< New sensor data.
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT, MessageType::SUBSCRIBE, MessageType::GET_CONFIG, MessageType::CAPTURE_DATA)

///
/// @brief
///     Sensor configuration parameters.
///
struct Config
{
    std::vector<aim::sim::time::Duration> update_intervals;  ///< [us] Time values indicating how often the sensor should be captured.
    aim::sim::time::Duration offset{ 0 };                    ///< [us] A time offset with that the capture is moved in each step
};

CREATE_SCHEMA(
    Config,
    "example/sensors/minimal_capture/interface/Config",
    "Config struct",
    (update_intervals, "[us] Time values indicating how often the sensor should be captured.", aim::sim::schemas::required()),
    (offset, "[us] A time offset with that the capture is moved in each step"))

AIM_SIM_GENERATE_SERIALIZER(Config, update_intervals, offset)

struct InitResponse
{
    DEFINE_RESPONSE(MessageType::INIT)

    std::string m_error_message;
};

struct InitRequest
{
    DEFINE_REQUEST(InitResponse)

    std::optional<Config> m_config;  ///< Configuration data for the sensor initialization.
};

AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)
AIM_SIM_GENERATE_SERIALIZER(InitRequest, m_config)

struct SubscribeRequest
{
    DEFINE_SUBSCRIBE(MessageType::SUBSCRIBE);
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(SubscribeRequest)

struct GetConfigResponse
{
    DEFINE_RESPONSE(MessageType::GET_CONFIG)

    Config m_config;
};

struct GetConfigRequest
{
    DEFINE_REQUEST(GetConfigResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(GetConfigRequest)
AIM_SIM_GENERATE_SERIALIZER(GetConfigResponse, m_config)

struct MinimalCaptureMessage
{
    DEFINE_SUBSCRIBE(MessageType::CAPTURE_DATA)

    aim::sim::time::Duration m_timestamp;  ///< Creation timestamp of the message (microseconds from the start of the simulation).
    std::string m_name;
    std::string m_vehicle_name;
};

AIM_SIM_GENERATE_SERIALIZER(MinimalCaptureMessage, m_timestamp)

}  // example::sensors::minimal_capture::interface
