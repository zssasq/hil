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

namespace example::driving::minimal_driving::interface {

// The id of plugin: <toolchain_name>/<plugin_name>
// In case of multi version development (using multiple version from same toolchain and plugin, optionally the version also can be defined here:
// <toolchain_name>/<plugin_name>@<version>
//   <toolchain name> == CMake Project name
//   <plugin name> == name of add_toolchain_plugin function
//   <version>== project version from CMake)
#define EXAMPLE_MINIMAL_DRIVING_NAME EXAMPLE_TOOLCHAIN_NAME "/minimal_driving@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = EXAMPLE_MINIMAL_DRIVING_NAME;

enum class MessageType : std::uint32_t
{
    INIT,        ///< Initialization message.
    GET_CONFIG,  ///< Getting config
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT, MessageType::GET_CONFIG)

///
/// @brief
///     Sensor configuration parameters.
///
struct Config
{
    aim::sim::time::Duration update_interval;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config, update_interval)
AIM_SIM_GENERATE_SERIALIZER(Config, update_interval)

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

}
