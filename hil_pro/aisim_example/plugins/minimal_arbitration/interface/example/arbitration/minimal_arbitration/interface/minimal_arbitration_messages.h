/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/network/interface/message_templates.h>
#include <aimotive/simulator/network/interface/std_serializers.h>

#include <cstdint>

namespace example::arbitration::minimal_arbitration::interface {

#define MINIMAL_ARBITRATION_SENSOR_PLUGIN_ID EXAMPLE_TOOLCHAIN_NAME "/minimal_arbitration@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = MINIMAL_ARBITRATION_SENSOR_PLUGIN_ID;

enum class MessageType : std::uint32_t
{
    INIT = 0
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT)

struct InitResponse
{
    DEFINE_RESPONSE(MessageType::INIT)

    std::string m_error_message;
};

struct InitRequest
{
    DEFINE_REQUEST(InitResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(InitRequest)
AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)

}