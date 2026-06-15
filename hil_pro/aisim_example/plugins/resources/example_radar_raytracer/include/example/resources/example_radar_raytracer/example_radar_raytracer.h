/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <example/resources/example_radar_raytracer/interface/example_radar_raytracer_config.h>

#include <aimotive/simengine/core/engine.h>
#include <aimotive/simengine/raytrace/raytrace_service.h>

#include <aimotive/simulator/utils/api_types/interface/primitive_compound_types.h>

#include <random>

#include <glm/mat4x4.hpp>

namespace aim::sim {
class ISensorAPI;
}

namespace example::resources::example_radar_raytracer {

/// @brief Interface for the radar raytracer
class IRadarRaytracer : public aim::sim::Raytracer
{
public:
    /// @brief Initializes the radar raytracer
    virtual void Init() = 0;

    /// @brief Updates the radar raytracer with the current state of the simulation
    virtual void Update(const glm::mat4x4& pom, const glm::dvec3& linear_velocity) = 0;

    /// @brief Returns the resources of the radar raytracer
    /// @return The resources of the radar raytracer
    virtual aim::sim::RaytracerResources& GetResources() const = 0;

    /// @brief Moves the radar targets
    /// @param targets The radar targets
    virtual void MoveRadarTargets(std::vector<interface::RadarTargetPoint>& targets) = 0;

    /// @brief Virtual destructor
    virtual ~IRadarRaytracer() = default;
};

class RadarRaytracer : public IRadarRaytracer
{
public:
    RadarRaytracer(interface::RadarRaytracerParameters config, aim::sim::ISensorAPI& sensor_api);
    ~RadarRaytracer() override;


    void Init() override;
    void Update(const glm::mat4x4& pom, const glm::dvec3& linear_velocity) override;
    void TraceRays(aim::sim::GpuCommandQueue& command_queue) override;
    void HandleMaterialAssetReplaced() override;
    void HandleSceneRecreated() override;
    void OnFinished() override;

    aim::sim::RaytracerResources& GetResources() const override
    {
        return *m_resources;
    }

    void MoveRadarTargets(std::vector<interface::RadarTargetPoint>& targets) override
    {
        targets = std::move(m_radar_targets);
    }

private:
    void OnRuntimeGeometriesLoaded(aim::sim::GpuCommandQueue& command_queue);
    interface::RadarRaytracerParameters m_params;

    glm::mat4x4 m_global_pom;
    glm::dvec3 m_current_ego_velocity;

    uint32_t m_max_num_horizontal_rays = 0;
    uint32_t m_max_num_vertical_rays = 0;
    std::vector<interface::RadarTargetPoint> m_radar_targets;
    uint32_t m_max_depth = 2;

    std::mt19937 m_angular_noise_seed_generator;  // NOSONAR - random is not used for cryptography here
    std::uniform_int_distribution<uint32_t> m_angular_noise_seed_distribution;

    std::mt19937 m_dropoff_seed_generator;  // NOSONAR - random is not used for cryptography here
    std::uniform_int_distribution<uint32_t> m_dropoff_distribution;

    bool m_scene_recreated = false;
    aim::sim::MeshNodeRecordFunction mesh_node_callback;

    std::unique_ptr<aim::sim::RaytracerResources> m_resources;
    std::unique_ptr<aim::sim::AccelerationStructureHandle> m_acceleration_structure;
    aim::sim::GpuPipeline* m_radar_pipeline;
    std::unique_ptr<aim::sim::GpuBuffer> m_radar_target_buffer;
    std::unique_ptr<aim::sim::GpuBuffer> m_relative_object_velocities_buffer;
    std::vector<std::byte> m_radar_material_vector;
    std::unique_ptr<aim::sim::GpuBuffer> m_radar_material_buffer;

    aim::sim::ISensorAPI& m_sensor_api;
    aim::sim::IRaytraceService& m_raytrace_service;
};
}
