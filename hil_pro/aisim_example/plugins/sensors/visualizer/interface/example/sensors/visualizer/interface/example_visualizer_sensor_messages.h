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

namespace example::sensors::visualizer::interface {


#define EXAMPLE_VISUALIZER_SENSOR_PLUGIN_ID EXAMPLE_TOOLCHAIN_NAME "/example_visualizer_sensor@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = EXAMPLE_VISUALIZER_SENSOR_PLUGIN_ID;

enum class MessageType : std::uint32_t
{
    INIT,  ///< Initialization message.
    SUBSCRIBE,
    GET_CONFIG,      ///< Getting config
    VISUALIZER_DATA  ///< New overlay sensor data.
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT, MessageType::SUBSCRIBE, MessageType::GET_CONFIG, MessageType::VISUALIZER_DATA)

///
/// @brief
///     Sensor configuration parameters.
///
struct Config
{
    std::vector<aim::sim::time::Duration> update_intervals;  ///< [us] Time values indicating how often the sensor should be captured.
    aim::sim::time::Duration offset{ 0 };                    ///< [us] A time offset with that the capture is moved in each step
    std::array<int, 2> position = { 0, 0 };                  ///< Top left corner of the overlay text box
    float scale = 1.0f;                                      ///< Scale of the text
    bool visualize = false;                                  ///< Whether the sensor should visualize the output or not
};

CREATE_SCHEMA(
    Config,
    "example/sensors/visualizer/interface/Config",
    "Sensor configuration parameters",
    (update_intervals, "[us] Time values indicating how often the sensor should be captured.", aim::sim::schemas::required()),
    (offset, "[us] A time offset with that the capture is moved in each step"),
    (position, "Top left corner of the overlay text box", aim::sim::schemas::required()),
    (scale, "Scale of the text", aim::sim::schemas::required()),
    (visualize, "Whether the sensor should visualize the output or not", aim::sim::schemas::required()))


AIM_SIM_GENERATE_SERIALIZER(Config, update_intervals, offset, position, scale, visualize)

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

    Config m_config;  ///< the config
};

struct GetConfigRequest
{
    DEFINE_REQUEST(GetConfigResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(GetConfigRequest)
AIM_SIM_GENERATE_SERIALIZER(GetConfigResponse, m_config)

struct ExampleVisualizerMessage
{
    DEFINE_SUBSCRIBE(MessageType::VISUALIZER_DATA)

    aim::sim::time::Duration m_timestamp;  ///< Creation timestamp of the message (microseconds from the start of the simulation).
};

AIM_SIM_GENERATE_SERIALIZER(ExampleVisualizerMessage, m_timestamp)

}
