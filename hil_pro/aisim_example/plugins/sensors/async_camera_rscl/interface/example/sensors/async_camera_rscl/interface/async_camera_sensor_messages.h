/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use
is governed by the express license under which they were provided to you
("License"), either under End User License Agreement, or Software License
Agreement for the use of aiSim as the case may be.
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

namespace example::sensors::async_camera_rscl::interface {

#define EXAMPLE_SENSORS_ASYNC_CAMERA_NAME \
    EXAMPLE_TOOLCHAIN_NAME                \
    "/rscl_async_camera@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = EXAMPLE_SENSORS_ASYNC_CAMERA_NAME;

enum class MessageType : std::uint32_t {
    INIT,        ///< Initialization message
    SUBSCRIBE,   ///< Subscription to the camera sensor's output
    GET_CONFIG,  ///< Get sensor config
    CAMERA_DATA  ///< New camera sensor data
};

AIM_SIM_SMART_ENUM(MessageType,
    MessageType::INIT,
    MessageType::SUBSCRIBE,
    MessageType::GET_CONFIG,
    MessageType::CAMERA_DATA)

struct PublishConfig {
    std::string             topic;
    uint32_t                width  = 0;
    uint32_t                height = 0;
    std::optional<uint32_t> gpu_id;
};

CREATE_SCHEMA(PublishConfig,
    "/aim/sim/sensors/camera/interface/PublishConfig",
    "Sensor data publish configuration parameters",
    (topic,
        "Topic name that used to publish to rscl",
        aim::sim::schemas::required()),
    (width, "Final width of image"),
    (height, "Final width of image"),
    (gpu_id, "GPU index for encode image"))

AIM_SIM_GENERATE_SERIALIZER(PublishConfig, topic, width, height, gpu_id)

struct Config {
    std::vector<aim::sim::time::Duration>
        update_intervals;  ///< [us] Time values indicating how often the sensor
                           ///< should be captured.
    aim::sim::time::Duration offset{
        0};  ///< [us] A time offset with that the capture is moved in each step
    PublishConfig publish_config;
    std::optional<aim::sim::resources::camera::interface::Config>
        camera_config;  ///< Camera configuration
};

CREATE_SCHEMA(Config,
    "/aim/sim/sensors/camera/interface/Config",
    "Sensor configuration parameters",
    (update_intervals,
        "[us] Time values indicating how often the sensor should be captured.",
        aim::sim::schemas::required()),
    (offset, "[us] A time offset with that the capture is moved in each step"),
    (publish_config, "Rscl publisher config"),
    (camera_config, "Camera configuration"))

AIM_SIM_GENERATE_SERIALIZER(
    Config, update_intervals, offset, publish_config, camera_config)

struct InitResponse {
    DEFINE_RESPONSE(MessageType::INIT)

    std::string m_error_message;  ///< Error message indicating the reason of a
                                  ///< failed initialization.
};

struct InitRequest {
    DEFINE_REQUEST(InitResponse)

    std::optional<Config>
        m_config;  ///< Configuration data for the sensor initialization.
};

AIM_SIM_GENERATE_SERIALIZER(InitRequest, m_config)
AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)

struct SubscribeRequest {
    DEFINE_SUBSCRIBE(MessageType::SUBSCRIBE)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(SubscribeRequest)

struct GetConfigResponse {
    DEFINE_RESPONSE(MessageType::GET_CONFIG)

    Config m_config;  ///< The sensor config
};

struct GetConfigRequest {
    DEFINE_REQUEST(GetConfigResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(GetConfigRequest)
AIM_SIM_GENERATE_SERIALIZER(GetConfigResponse, m_config)

/**
 * @brief Subscriptable camera message type with optional color image data.
 */
struct ColorImageMessage {
    DEFINE_SUBSCRIBE(MessageType::CAMERA_DATA)

    std::string m_vehicle_name;  ///< ego name
    std::string m_name;          ///< Sensor name

    aim::sim::time::Duration
        m_timestamp;  ///< Creation timestamp of the message (microseconds from
                      ///< the start of the simulation).
    aim::sim::time::Duration m_rtimestamp;  ///< Real sim timestamp, system time
    uint64_t                 m_sequence_number;  ///< Message Sequence number
    uint8_t                  m_frame_type;
    uint8_t                  m_frame_format;
    uint16_t                 m_width;
    uint16_t                 m_height;
    // aim::sim::resources::camera::interface::ColorImage
    //     m_color_image;  ///< A camera color image according to the render
    ///< properties.
    std::vector<uint8_t> m_data;
};

AIM_SIM_GENERATE_SERIALIZER(ColorImageMessage,
    m_vehicle_name,
    m_name,
    m_timestamp,
    m_rtimestamp,
    m_frame_type,
    m_frame_format,
    m_width,
    m_height,
    m_sequence_number,
    // m_color_image,
    m_data)

}  // namespace example::sensors::async_camera_rscl::interface
