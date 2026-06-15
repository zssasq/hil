/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/utils/memutils/interface/double_end_buffer.h>
#include <aimotive/simulator/utils/api_types/interface/primitive_compound_types.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>
#include <aimotive/simulator/utils/schemas/schemas.h>
#include <nlohmann/json.hpp>

namespace example::resources::example_radar_raytracer::interface {

///
/// \brief
///     A raytrace configuration for radar
///
struct RadarRaytracerConfig
{
    // clang-format off
    float horizontal_resolution_deg = 4.0f; ///< Horizontal resolution for the underlying raytrace algorithm. Also affects max number of rays horizontally to be used.
    float vertical_resolution_deg = 4.0f;   ///< Vertical resolution for the underlying raytrace algorithm. Also affects max number of rays vertically to be used.
    float angular_noise_ev = 0.0f;          ///< [rad] Sets the expected value parameter for the Gaussian distributed angular noise.
    float angular_noise_st_dev = 0.0f;      ///< [rad] Sets the standard deviation parameter for the Gaussian distributed angular noise.
    float power_threshold = 0.05f;          ///< Discards returned signals that are weaker than this threshold from raytrace result.
    float dropoff_ratio_for_objects_without_radar_material = 0.8f;  ///< Determines what percentage of objects without radar material is to be discarded during raytrace. Proportion between 0.0..1.0.
    std::optional<uint32_t> gpu_id;       ///< The gpu to use for ray tracing.
    std::optional<std::string> closest_hit_shader_source;    ///< Source code of the closest hit shader program, received from the client
    // clang-format on
};

CREATE_SCHEMA(
    RadarRaytracerConfig,
    "example/resources/example_radar_raytracer/interface/RadarRaytracerConfig",
    "Sensor configuration parameters",
    (horizontal_resolution_deg,
     "Horizontal resolution for the underlying raytrace algorithm. Also affects max number of rays horizontally to be used.",
     aim::sim::schemas::required()),
    (vertical_resolution_deg,
     "Vertical resolution for the underlying raytrace algorithm. Also affects max number of rays vertically to be used.",
     aim::sim::schemas::required()),
    (angular_noise_ev, "[rad] Sets the expected value parameter for the Gaussian distributed angular noise.", aim::sim::schemas::required()),
    (angular_noise_st_dev, "[rad] Sets the standard deviation parameter for the Gaussian distributed angular noise.", aim::sim::schemas::required()),
    (power_threshold, "Discards returned signals that are weaker than this threshold from raytrace result.", aim::sim::schemas::required()),
    (dropoff_ratio_for_objects_without_radar_material,
     "Determines what percentage of objects without radar material is to be discarded during raytrace. Proportion between 0.0..1.0.",
     aim::sim::schemas::required()),
    (gpu_id, "The gpu to use for ray tracing."),
    (closest_hit_shader_source, "Source code of the closest hit shader program, received from the client"))

AIM_SIM_GENERATE_SERIALIZER(
    RadarRaytracerConfig,
    horizontal_resolution_deg,
    vertical_resolution_deg,
    angular_noise_ev,
    angular_noise_st_dev,
    power_threshold,
    dropoff_ratio_for_objects_without_radar_material,
    gpu_id,
    closest_hit_shader_source)

struct RadarRaytracerParameters
{
    RadarRaytracerConfig m_configuration;
    float m_horizontal_fov;
    float m_vertical_fov;
    aim::sim::api::float2 m_depth_range;
};

struct RadarTargetPoint
{
    uint32_t m_object_id = std::numeric_limits<uint32_t>::max();
    uint32_t m_instance_id = std::numeric_limits<uint32_t>::max();
    float m_position_m[3] = { 0.0f, 0.0f, 0.0f };
    float m_velocity_mps[3] = { 0.0f, 0.0f, 0.0f };
    float m_power_db = 0.0f;
    float m_rcs_m2 = 0.0f;
    float m_noise_db = 0.0f;
    bool m_is_absolute_velocity = false;
};

}  // example::resources::example_radar_raytracer::interface
