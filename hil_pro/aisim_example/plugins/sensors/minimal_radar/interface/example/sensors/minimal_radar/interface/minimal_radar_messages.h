/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/utils/enum_helper/interface/aim_sim_smart_enum.h>
#include <aimotive/simulator/utils/memutils/interface/double_end_buffer.h>

#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/builtin_type_serializers.h>
#include <aimotive/simulator/network/interface/message_templates.h>
#include <aimotive/simulator/utils/api_types/interface/primitive_compound_type_serializers.h>
#include <aimotive/simulator/sensors/common/interface/common_messages.h>
#include <aimotive/simulator/resources/common/frustum_culling/frustum_config.h>
#include <example/resources/example_radar_raytracer/interface/example_radar_raytracer_config.h>

#include <aimotive/simulator/utils/traffic_light_utils/interface/traffic_light_types.h>

#include <cstdint>

namespace example::sensors::minimal_radar::interface {


#define MINIMAL_RADAR_SENSOR_PLUGIN_ID EXAMPLE_TOOLCHAIN_NAME "/minimal_radar_sensor@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = MINIMAL_RADAR_SENSOR_PLUGIN_ID;

///
/// \brief
///     Network communication message types
///
enum class MessageType : std::uint32_t
{
    INIT,        ///< Sensor initialization request
    GET_CONFIG,  ///< Getting config
    RADAR_DATA   ///< Message with radar data bundled
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT, MessageType::GET_CONFIG, MessageType::RADAR_DATA)

///
/// \brief
///     Radar sensor configuration
///
struct Config
{
    // clang-format off
    aim::sim::sensors::common::interface::Mounting mounting;                                ///< General position & rotation configuration
    std::vector<aim::sim::time::Duration> update_intervals;                       ///< [us] Time values indicating how often the sensor should be captured.
    aim::sim::time::Duration offset{ 0 };                                         ///< [us] A time offset with that the capture is moved in each step
    example::resources::example_radar_raytracer::interface::RadarRaytracerConfig raytrace_config;          ///< Raytrace based detection configuration. \sa RadarRaytracerConfig
    aim::sim::resources::interface::FrustumCullConfig frustum_config;              ///< General parameters for the sensor's frustum settings. Radars support all-around detection by setting both FoVs of the frustum to 360 degreee. In any other situation FoVs above 179 degree are invalid. \sa FrustumCullConfig
    bool need_target_list = false;                                       ///< Whether radar point targets are also requested from the sensor. Switches Raytrace based additional detection logic on or off

    double tracking_probability = 0.0f;                                  ///< Probability between 0.0..1.0.  Introduces noise in the tracking state. Sets the chance of recovery of a previously missed object due to the noise.
    double tracking_miss_probability = 0.0f;                             ///< Probability between 0.0..1.0. Introduces noise in the tracking state. Sets the chance of randomly loosing/missing an otherwise completely detected object.
    uint32_t tracking_generator_seed = 8671u;                            ///< Seed for the tracking state random number generator
    uint32_t tracking_miss_generator_seed = 8672u;                       ///< Seed for the tracking missed state random number generator

    uint32_t num_horizontal_rays = 32u;                                  ///< Parameter for the occlusion algorithm. Sets how many horizontal rays to use, affects precision, but performance too.
    uint32_t num_vertical_rays = 32u;                                    ///< Parameter for the occlusion algorithm. Sets how many vertical rays to use, affects precision, but performance too.

    // clang-format on
};

CREATE_SCHEMA(
    Config,
    "example/sensors/minimal_radar/interface/Config",
    "Sensor configuration parameters",
    (update_intervals, "[us] Time values indicating how often the sensor should be captured.", aim::sim::schemas::required()),
    (offset, "[us] A time offset with that the capture is moved in each step"),
    (mounting, "General position & rotation configuration", aim::sim::schemas::required()),
    (raytrace_config, "Raytrace based detection configuration. RadarRaytracerConfig", aim::sim::schemas::required()),
    (frustum_config,
     "General parameters for the sensor's frustum settings. Radars support all-around detection by setting both FoVs of the frustum to 360 degreee. In any "
     "other situation FoVs above 179 degree are invalid. FrustumCullConfig",
     aim::sim::schemas::required()),
    (need_target_list,
     "Whether radar point targets are also requested from the sensor. Switches Raytrace based additional detection logic on or off",
     aim::sim::schemas::required()),

    (tracking_probability,
     "Probability between 0.0..1.0.  Introduces noise in the tracking state. Sets the chance of recovery of a previously missed object due to the noise.",
     aim::sim::schemas::required()),
    (tracking_miss_probability,
     "Probability between 0.0..1.0. Introduces noise in the tracking state. Sets the chance of randomly loosing/missing an otherwise completely detected "
     "object.",
     aim::sim::schemas::required()),
    (tracking_generator_seed, "Seed for the tracking state random number generator", aim::sim::schemas::required()),
    (tracking_miss_generator_seed, "Seed for the tracking missed state random number generator", aim::sim::schemas::required()),
    (num_horizontal_rays,
     "Parameter for the occlusion algorithm. Sets how many horizontal rays to use, affects precision, but performance too.",
     aim::sim::schemas::required()),
    (num_vertical_rays,
     "Parameter for the occlusion algorithm. Sets how many vertical rays to use, affects precision, but performance too.",
     aim::sim::schemas::required()))

AIM_SIM_GENERATE_SERIALIZER(
    Config,
    mounting,
    update_intervals,
    offset,
    raytrace_config,
    frustum_config,
    need_target_list,
    tracking_probability,
    tracking_miss_probability,
    tracking_generator_seed,
    tracking_miss_generator_seed,
    num_horizontal_rays,
    num_vertical_rays)

struct InitResponse
{
    DEFINE_RESPONSE(MessageType::INIT)

    std::string m_error_message;  ///< Error message describing the reason of a failed initialization.
};

struct InitRequest
{
    DEFINE_REQUEST(InitResponse)

    std::optional<Config> m_config;  ///< Configuration for the sensor initialization.
};

AIM_SIM_GENERATE_SERIALIZER(InitRequest, m_config)
AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)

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


struct RadarTarget
{
    uint32_t m_object_id = std::numeric_limits<uint32_t>::max();    ///< ID of the object the detected point belongs to
    uint32_t m_instance_id = std::numeric_limits<uint32_t>::max();  ///< Instance ID of the instance within the object's mesh,
    aim::sim::api::float3 m_position_m = { 0.0f, 0.0f, 0.0f };      ///< [m] 3D position of the target. X, Y, Z coordinates in the sensor coordinate system
    aim::sim::api::float3 m_velocity_mps = { 0.0f, 0.0f, 0.0f };    ///< [m/s] Velocity vector of the target
    float m_azimuth;                                                ///< [deg] azimuth of the measurement
    float m_elevation;                                              ///< [deg] elevation of the measurement
    float m_distance;                                               ///< [m] distance of the target
    float m_radial_speed;                                           ///< [rad/sec] radial speed of the target
    float m_power_db = 0.0f;                                        ///< [dB] Power or signal strength to the target
    float m_rcs_m2 = 0.0f;                                          ///< [m^2] Radar cross section of the target
    float m_noise_db = 0.0f;                                        ///< [dB] Noise level of the target
    bool m_is_absolute_velocity =
        false;  ///<  Indicates whether the given velocity is absolute (world-space) instead of relative (sensor-space) to the ego car.
};

AIM_SIM_GENERATE_SERIALIZER(
    RadarTarget,
    m_object_id,
    m_instance_id,
    m_position_m,
    m_velocity_mps,
    m_azimuth,
    m_elevation,
    m_distance,
    m_radial_speed,
    m_power_db,
    m_rcs_m2,
    m_noise_db,
    m_is_absolute_velocity)

struct RadarMessage
{
    DEFINE_SUBSCRIBE(MessageType::RADAR_DATA)

    std::string m_vehicle_name;            ///< ego name
    std::string m_name;                    ///< Sensor name
    aim::sim::time::Duration m_timestamp;  ///< Creation timestamp of the message (microseconds from the start of the simulation).
    std::uint64_t m_sequence_number;       ///< Sequence number

    aim::sim::sensors::common::interface::Mounting m_mounting;  ///< Local position and orientation of radar in the body coordinate system
    std::vector<RadarTarget> m_targets;                         ///< Collection of all targets detected by a radar
};

AIM_SIM_GENERATE_SERIALIZER(RadarMessage, m_vehicle_name, m_name, m_timestamp, m_sequence_number, m_targets)

}  // namespace example::sensors::minimal_radar::interface
