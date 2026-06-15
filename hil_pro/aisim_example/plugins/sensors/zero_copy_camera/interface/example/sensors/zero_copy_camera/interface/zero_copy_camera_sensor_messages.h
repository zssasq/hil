/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/utils/schemas/schemas.h>
#include <aimotive/simulator/network/interface/message_templates.h>
#include <aimotive/simulator/sensors/common/interface/common_messages.h>
#include <aimotive/simulator/resources/camera/interface/camera_messages.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/builtin_type_serializers.h>

#include <aimotive/simulator/utils/enum_helper/interface/aim_sim_smart_enum.h>

#include <cstdint>

namespace example::sensors::zero_copy_camera::interface {

#define EXAMPLE_SENSORS_ZERO_COPY_CAMERA_NAME EXAMPLE_TOOLCHAIN_NAME "/example_sensors_zero_copy_camera@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = EXAMPLE_SENSORS_ZERO_COPY_CAMERA_NAME;

enum class MessageType : std::uint32_t
{
    INIT,        ///< Initialization message
    SUBSCRIBE,   ///< Subscription to the camera sensor's output
    GET_CONFIG,  ///< Get sensor config
    CAMERA_DATA  ///< New camera sensor data
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT, MessageType::SUBSCRIBE, MessageType::GET_CONFIG, MessageType::CAMERA_DATA)

struct Config
{
    std::vector<aim::sim::time::Duration> update_intervals;                       ///< [us] Time values indicating how often the sensor should be captured.
    aim::sim::time::Duration offset{ 0 };                                         ///< [us] A time offset with that the capture is moved in each step
    std::optional<aim::sim::resources::camera::interface::Config> camera_config;  ///< Camera configuration
};

CREATE_SCHEMA(
    Config,
    "/aim/sim/sensors/camera/interface/Config",
    "Sensor configuration parameters",
    (update_intervals, "[us] Time values indicating how often the sensor should be captured.", aim::sim::schemas::required()),
    (offset, "[us] A time offset with that the capture is moved in each step"),
    (camera_config, "Camera configuration"))

AIM_SIM_GENERATE_SERIALIZER(Config, update_intervals, offset, camera_config)

struct InitResponse
{
    DEFINE_RESPONSE(MessageType::INIT)

    std::string m_error_message;  ///< Error message indicating the reason of a failed initialization.
};

struct InitRequest
{
    DEFINE_REQUEST(InitResponse)

    std::optional<Config> m_config;  ///< Configuration data for the sensor initialization.
};

AIM_SIM_GENERATE_SERIALIZER(InitRequest, m_config)
AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)

struct SubscribeRequest
{
    DEFINE_SUBSCRIBE(MessageType::SUBSCRIBE)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(SubscribeRequest)

struct GetConfigResponse
{
    DEFINE_RESPONSE(MessageType::GET_CONFIG)

    Config m_config;  ///< The sensor config
};

struct GetConfigRequest
{
    DEFINE_REQUEST(GetConfigResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(GetConfigRequest)
AIM_SIM_GENERATE_SERIALIZER(GetConfigResponse, m_config)

/**
 * @brief Subscriptable camera message type with optional color image data.
 */
struct ColorImageMessage
{
    DEFINE_SUBSCRIBE(MessageType::CAMERA_DATA)

    std::string m_vehicle_name;  ///< ego name
    std::string m_name;          ///< Sensor name

    aim::sim::time::Duration m_timestamp;  ///< Creation timestamp of the message (microseconds from the start of the simulation).
    uint64_t m_sequence_number;            ///< Message Sequence number
    std::optional<aim::sim::resources::camera::interface::ColorImage> m_color_image;  ///< A camera color image according to the render properties.
};

AIM_SIM_GENERATE_SERIALIZER(ColorImageMessage, m_vehicle_name, m_name, m_timestamp, m_sequence_number, m_color_image)

/**
 * @brief Custom convert_to function to be able to receive camera message without copying the image data
 * 
 * Moves the data to the buffer, then fills out the other parameters in reverse (by inserting to the front)
 */
inline aim::sim::DoubleEndBuffer convert_to(ColorImageMessage&& msg)
{
    aim::sim::DoubleEndBuffer buffer = std::move(msg.m_color_image->m_data);
    buffer.push_front(msg.m_color_image->m_height);
    buffer.push_front(msg.m_color_image->m_width);
    buffer.push_front(msg.m_color_image->m_name);
    buffer.push_front(msg.m_color_image->m_image_type);
    buffer.push_front(msg.m_sequence_number);
    buffer.push_front(msg.m_timestamp);
    buffer.push_front(msg.m_name);
    buffer.push_front(msg.m_vehicle_name);
    return buffer;
}

/**
 * @brief Custom convert_to function to be able to send camera message without copying the image data
 * 
 * Reads the message parameters to a point where only the camera image data remains in the buffer.
 * Moves the image data instead of copying it.
 */
inline ColorImageMessage convert_from(aim::sim::DoubleEndBuffer&& buffer, const ColorImageMessage&)
{
    ColorImageMessage msg;
    aim::sim::DoubleEndBuffer::ByteOrder order = aim::sim::DoubleEndBuffer::ByteOrder::Local;

    msg.m_vehicle_name = buffer.pop_front<std::string>(order);
    msg.m_name = buffer.pop_front<std::string>(order);
    msg.m_timestamp = buffer.pop_front<aim::sim::time::Duration>(order);
    msg.m_sequence_number = buffer.pop_front<uint64_t>(order);

    msg.m_color_image = aim::sim::resources::camera::interface::ColorImage();
    msg.m_color_image->m_image_type = buffer.pop_front<aim::sim::resources::camera::interface::ImageType>(order);
    msg.m_color_image->m_name = buffer.pop_front<std::string>(order);
    msg.m_color_image->m_width = buffer.pop_front<uint32_t>(order);
    msg.m_color_image->m_height = buffer.pop_front<uint32_t>(order);
    msg.m_color_image->m_data = std::move(buffer);

    return msg;
}

}  // namespace example::sensors::zero_copy_camera::interface
