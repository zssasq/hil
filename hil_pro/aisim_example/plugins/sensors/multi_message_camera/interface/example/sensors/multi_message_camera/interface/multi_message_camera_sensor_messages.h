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

namespace example::sensors::multi_message_camera::interface {

#define EXAMPLE_SENSORS_MULTI_MESSAGE_CAMERA_NAME EXAMPLE_TOOLCHAIN_NAME "/example_sensors_multi_message_camera@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = EXAMPLE_SENSORS_MULTI_MESSAGE_CAMERA_NAME;

enum class MessageType : std::uint32_t
{
    INIT,         ///< Initialization message
    SUBSCRIBE,    ///< Subscription to the camera sensor's output
    GET_CONFIG,   ///< Get sensor config
    CAMERA_DATA,  ///< New camera sensor data
    CAMERA_COLOR_IMAGE_DATA,
    CAMERA_SEGMENTATION_IMAGE_DATA,
    DUMMY_MSG
};

AIM_SIM_SMART_ENUM(
    MessageType,
    MessageType::INIT,
    MessageType::SUBSCRIBE,
    MessageType::GET_CONFIG,
    MessageType::CAMERA_DATA,
    MessageType::CAMERA_COLOR_IMAGE_DATA,
    MessageType::CAMERA_SEGMENTATION_IMAGE_DATA,
    MessageType::DUMMY_MSG)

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

struct DummyMessage
{
    DEFINE_SUBSCRIBE(MessageType::DUMMY_MSG)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(DummyMessage)

/**
 * @brief Contains common members of the camera sensor messages
 * 
 * Non subscriptable, created for inheritance.
 */
struct CameraMessage
{
    std::string m_vehicle_name;  ///< ego name
    std::string m_name;          ///< Sensor name

    aim::sim::time::Duration m_timestamp;  ///< Creation timestamp of the message (microseconds from the start of the simulation).
    uint64_t m_sequence_number;            ///< Message Sequence number
};

AIM_SIM_GENERATE_SERIALIZER(CameraMessage, m_vehicle_name, m_name, m_timestamp, m_sequence_number)

/**
 * @brief Subscribtable, extended camera message
 * 
 * Contains color image data.
 */
struct ColorImageMessage : CameraMessage
{
    DEFINE_SUBSCRIBE(MessageType::CAMERA_COLOR_IMAGE_DATA)

    aim::sim::resources::camera::interface::ColorImage m_color_image;  ///< A camera color image according to the render properties.
};

AIM_SIM_EXTEND_GENERATED_SERIALIZER(CameraMessage, ColorImageMessage, m_color_image)

/**
 * @brief Subscribtable, extended camera message
 * 
 * Contains segmentation image data.
 */
struct SegmentationImageMessage : CameraMessage
{
    DEFINE_SUBSCRIBE(MessageType::CAMERA_SEGMENTATION_IMAGE_DATA)

    aim::sim::resources::camera::interface::SegmentationImage m_segmentation_image;  ///< A segmentation image.
};

AIM_SIM_EXTEND_GENERATED_SERIALIZER(CameraMessage, SegmentationImageMessage, m_segmentation_image)

/**
 * @brief Variant type to be able to handle multiple types of messages via the sensor proxy
 */
using CameraMessageTypes = std::variant<ColorImageMessage, SegmentationImageMessage>;

}  // namespace example::sensors::multi_message_camera::interface
