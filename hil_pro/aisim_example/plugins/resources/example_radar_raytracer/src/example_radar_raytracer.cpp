/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/resources/example_radar_raytracer/example_radar_raytracer.h>

#include "aimotive/simengine/asset/i_gpu_program.h"
#include "aimotive/simengine/asset/gpu_buffer.h"
#include <aimotive/simulator/sensor_api/i_sensor_api.h>
#include <aimotive/simulator/utils/profiler/interface/profiler.h>
#include "aimotive/simengine/core/actor.h"
#include "aimotive/simengine/core/mesh_node.h"
#include "aimotive/simengine/core/instanced_mesh.h"

#include "aimotive/simengine/file_system/file_system.h"
#include "aimotive/simulator/utils/io/writable_uri_resolver.h"
#include "aimotive/simulator/utils/io/file_protocol_mapper.h"
#include "raytrace/minimal_radar/radar_bindless_resources_cpu.h"

#include <gsl/gsl>

namespace {

uint32_t GetObjectId(const aim::sim::InstancedMesh& mesh)
{
    return mesh.GetObjectID();
}

uint32_t GetObjectId(const aim::sim::MeshNode& mesh)
{
    return mesh.GetOwner()->GetObjectID();
}
}  // namespace

namespace example::resources::example_radar_raytracer {

RadarRaytracer::RadarRaytracer(interface::RadarRaytracerParameters params, aim::sim::ISensorAPI& sensor_api)
    : m_params(std::move(params))
    , m_max_num_horizontal_rays(static_cast<uint32_t>(1 + glm::floor(m_params.m_horizontal_fov / m_params.m_configuration.horizontal_resolution_deg)))
    , m_max_num_vertical_rays(static_cast<uint32_t>(1 + glm::floor(m_params.m_vertical_fov / m_params.m_configuration.vertical_resolution_deg)))
    , m_sensor_api(sensor_api)
    , m_raytrace_service(m_sensor_api.GetRaytraceServiceInterface())
{
    m_angular_noise_seed_generator.seed(825668);
}

RadarRaytracer::~RadarRaytracer() = default;

void RadarRaytracer::Init()
{
    const auto device_id = m_raytrace_service.AcquireDevice(m_params.m_configuration.gpu_id);
    m_resources = m_raytrace_service.AllocateResourcesForRaytracer(device_id);
    m_resources->SetDebugName("Radar sensor");
    m_acceleration_structure = m_resources->CreateAccelerationStructure();

    aim::sim::utils::io::FileProtocolMapper& file_protocol_mapper = aim::sim::utils::io::WritableUriResolver::GetFileProtocolMapper();
    auto exec_path = std::filesystem::path(aim::sim::io::GetExecutablePath());
    file_protocol_mapper.AddProtocol("toolchain_shader_relative", exec_path / "../../toolchains/toolchain_example-1.0.0/lib/shaders");
    m_sensor_api.SetFileProtocolMapper(file_protocol_mapper);

    {
        // use absolute path protocol (absolute to the aisim server executable)
        auto raygen_program = aim::sim::raytrace_utils::CreateRaytraceGpuProgram(
            "radar.rgen", "toolchain_shader_relative://raytrace/minimal_radar/radar_rgen.glsl", m_resources->GetEngine());
        raygen_program->ResetDefines();
        raygen_program->AddDefineUInt("UINT_MAX", std::numeric_limits<uint32_t>::max());

        // use toolchain shader absolute path protocol
        auto miss_program = aim::sim::raytrace_utils::CreateRaytraceGpuProgram(
            "radar.rmiss", "toolchain_shader_relative://raytrace/minimal_radar/radar_rmiss.glsl", m_resources->GetEngine());
        miss_program->ResetDefines();
        miss_program->AddDefineUInt("UINT_MAX", std::numeric_limits<uint32_t>::max());

        // use toolchain shader absolute path protocol
        auto any_hit = aim::sim::raytrace_utils::CreateRaytraceGpuProgram(
            "radar.rahit", "toolchain_shader_relative://raytrace/minimal_radar/radar_rahit.glsl", m_resources->GetEngine());
        any_hit->ResetDefines();
        any_hit->AddDefineUInt("UINT_MAX", std::numeric_limits<uint32_t>::max());

        // or load the shader from source string
        std::string closest_hit_source = "source://" + *m_params.m_configuration.closest_hit_shader_source;

        auto closest_hit = aim::sim::raytrace_utils::CreateRaytraceGpuProgram("closest_hit_program", closest_hit_source, m_resources->GetEngine());
        closest_hit->ResetDefines();
        closest_hit->AddDefineUInt("UINT_MAX", std::numeric_limits<uint32_t>::max());

        std::map<std::string, aim::sim::RaytraceHitShaderGroup, std::less<>> hit_groups;
        hit_groups["radar"] = { nullptr, any_hit, closest_hit, false, true };
        hit_groups["radar_prec"] = { nullptr, nullptr, nullptr, false, false };

        m_radar_material_vector.resize(sizeof(shader::RadarMaterial) * m_resources->GetGeometryCount());
        auto* radar_materials = reinterpret_cast<shader::RadarMaterial*>(m_radar_material_vector.data());

        auto CreateHitRecord = [&](const auto& mesh, uint32_t geometry_id, uint32_t instance_id) -> aim::sim::RaytraceHitRecord
        {
            aim::sim::RaytraceHitRecord rt_hit_record;
            rt_hit_record.m_hit_group_name = "radar";

            auto* radar_materials = reinterpret_cast<shader::RadarMaterial*>(m_radar_material_vector.data());
            auto& radar_material = radar_materials[geometry_id];
            radar_material = shader::RadarMaterial{};
            const auto& seg = mesh.GetMeshProperties().m_segmentation;
            if (seg.IsValid())
            {
                radar_material.object_id = GetObjectId(mesh);
                radar_material.instance_id = instance_id;

                if ("Truck" == seg.GetSemanticLabel() || "Bus" == seg.GetSemanticLabel())
                {
                    radar_material.b = 6484.998540967355f;
                    radar_material.s = 250744482421657.25f;
                    radar_material.a_a = 23.974589699591064f;
                    radar_material.a_r = 0.6036366053480172f;
                    radar_material.reflection_probability = 0.9f;
                }
                else if ("Car" == seg.GetSemanticLabel() || "Motorcycle" == seg.GetSemanticLabel())
                {
                    radar_material.b = 13652.999643039062f;
                    radar_material.s = 60464818838.6172f;
                    radar_material.a_a = 71.51218777949836f;
                    radar_material.a_r = 1.2489198194318143f;
                    radar_material.reflection_probability = 0.9f;
                }
                else if ("GuardRail" == seg.GetSemanticLabel() || "LaneDivider" == seg.GetSemanticLabel())
                {
                    radar_material.b = 16748.272097989342f;
                    radar_material.s = 1099695822034255.0f;
                    radar_material.a_a = 21.5136765986891f;
                    radar_material.a_r = 0.6551206555675011f;
                    radar_material.reflection_probability = 0.5f;
                }
            }

            return rt_hit_record;
        };
        auto CreateProceduralGeometryHitRecord = [&](aim::sim::ProceduralGeometryType /*type*/, uint32_t geometry_id) -> aim::sim::RaytraceHitRecord
        {
            aim::sim::RaytraceHitRecord rt_hit_record;
            rt_hit_record.m_hit_group_name = "radar_prec";
            auto& radar_material = radar_materials[geometry_id];
            radar_material = shader::RadarMaterial{};
            return rt_hit_record;
        };
        mesh_node_callback = CreateHitRecord;

        m_radar_pipeline = m_resources->CreateRaytracePipeline(
            "radar_pipeline", raygen_program, { miss_program }, hit_groups, 1, false, mesh_node_callback, CreateHitRecord, CreateProceduralGeometryHitRecord);
    }

    m_relative_object_velocities_buffer = m_raytrace_service.CreateGpuBuffer(
        "relative object velocities buffer", aim::sim::GpuBufferType::SSBO, sizeof(glm::vec3) * m_resources->GetGeometryCount(), {});
    m_radar_material_buffer = m_raytrace_service.CreateGpuBuffer(
        "radar material buffer", aim::sim::GpuBufferType::SSBO, static_cast<uint32_t>(m_radar_material_vector.size()), gsl::as_bytes(m_radar_material_vector));

    static_assert(sizeof(shader::RadarTarget) == sizeof(interface::RadarTargetPoint));
    m_radar_target_buffer = m_raytrace_service.CreateGpuBuffer(
        "radar target buffer", aim::sim::GpuBufferType::SSBO,
        static_cast<uint32_t>(sizeof(interface::RadarTargetPoint) * m_max_num_horizontal_rays * m_max_num_vertical_rays), {});
}

void RadarRaytracer::OnRuntimeGeometriesLoaded(aim::sim::GpuCommandQueue& command_queue)
{
    m_radar_pipeline->OnRuntimeGeometriesLoaded(command_queue, mesh_node_callback);
    m_radar_material_vector.resize(sizeof(shader::RadarMaterial) * m_resources->GetGeometryCount());

    m_relative_object_velocities_buffer = m_raytrace_service.CreateGpuBuffer(
        "relative object velocities buffer", aim::sim::GpuBufferType::SSBO, sizeof(glm::vec3) * m_resources->GetGeometryCount(), {});
    m_radar_material_buffer = m_raytrace_service.CreateGpuBuffer(
        "radar material buffer", aim::sim::GpuBufferType::SSBO, static_cast<uint32_t>(m_radar_material_vector.size()), gsl::as_bytes(m_radar_material_vector));
    m_scene_recreated = false;
}

void RadarRaytracer::Update(const glm::mat4x4& pom, const glm::dvec3& linear_velocity)
{
    m_global_pom = pom;
    m_current_ego_velocity = linear_velocity;
}

void RadarRaytracer::HandleMaterialAssetReplaced()
{
}

void RadarRaytracer::HandleSceneRecreated()
{
    m_scene_recreated = true;
}

void RadarRaytracer::TraceRays(aim::sim::GpuCommandQueue& command_queue)
{
    AIM_SIM_PROFILE_BLOCK(__FUNCTION__);
    if (m_scene_recreated)
    {
        OnRuntimeGeometriesLoaded(command_queue);
    }

    auto world_to_sensor_space = glm::inverse(m_global_pom);
    const glm::vec3 ego_velocity = m_current_ego_velocity;
    const auto relative_ego_velocity_ss = world_to_sensor_space * glm::vec4(-ego_velocity, 0.0f);
    uint32_t i = 0;
    gsl::span<glm::vec3> relative_object_velocities = command_queue.UpdateBuffer<glm::vec3>(m_resources->GetDeviceId(), *m_relative_object_velocities_buffer);
    auto UpdateVelocitiesMN = [&](const aim::sim::MeshNode& mesh, uint32_t /*geometry_id*/, uint32_t /*instance_id*/)
    {
        relative_object_velocities[i] = world_to_sensor_space * glm::vec4(mesh.GetOwner()->GetLinearVelocity() - ego_velocity, 0.0f);
        i++;
    };
    auto UpdateVelocitiesIM = [&](const aim::sim::InstancedMesh& /*mesh*/, uint32_t /*geometry_id*/, uint32_t /*instance_id*/)
    {
        relative_object_velocities[i] = relative_ego_velocity_ss;
        i++;
    };
    auto UpdateVelocitiesProc = [&](aim::sim::ProceduralGeometryType /*type*/, uint32_t /*geometry_id*/)
    {
        relative_object_velocities[i] = relative_ego_velocity_ss;
        i++;
    };
    m_resources->ForAllGeometry(UpdateVelocitiesMN, UpdateVelocitiesIM, UpdateVelocitiesProc);

    m_acceleration_structure->Build();
    command_queue.Barrier({}, {}, { m_acceleration_structure.get() });

    // Trace rays
    {
        shader::RadarTransformParams transform_params;
        transform_params.pom = m_global_pom;
        transform_params.inv_pom = glm::inverse(m_global_pom);

        shader::RadarArgs params;

        const auto as_indices = m_acceleration_structure->GetAccelerationStructureResourceIndices();
        params.acceleration_structure_index = as_indices.m_acceleration_structure_index;
        params.particle_less_acceleration_structure_index = as_indices.m_particle_less_acceleration_structure_index;
        params.prev_skinned_vertex_buffer_index = as_indices.m_prev_skinned_vertex_buffer_index;
        params.current_skinned_vertex_buffer_index = as_indices.m_current_skinned_vertex_buffer_index;

        params.radar_target_buffer_index = m_radar_target_buffer->GetBufferResourceIndex();
        params.radar_material_buffer_index = m_radar_material_buffer->GetBufferResourceIndex();
        params.relative_object_velocities_buffer_index = m_relative_object_velocities_buffer->GetBufferResourceIndex();

        params.h_ang_res = m_params.m_configuration.horizontal_resolution_deg;
        params.v_ang_res = m_params.m_configuration.vertical_resolution_deg;
        params.power_threshold = m_params.m_configuration.power_threshold;
        params.min_range = m_params.m_depth_range.x;
        params.max_range = m_params.m_depth_range.y;
        params.max_depth = m_max_depth;
        params.angular_noise_seed = m_angular_noise_seed_distribution(m_angular_noise_seed_generator);
        params.angular_noise_ev = m_params.m_configuration.angular_noise_ev;
        params.angular_noise_stdev = m_params.m_configuration.angular_noise_st_dev;
        params.dropoff_seed = m_dropoff_distribution(m_dropoff_seed_generator);
        params.dropoff_ratio_for_objects_without_radar_material = m_params.m_configuration.dropoff_ratio_for_objects_without_radar_material;
        params.h_ang_fov = m_params.m_horizontal_fov;
        params.v_ang_fov = m_params.m_vertical_fov;

        command_queue.TraceRays(
            *m_radar_pipeline, m_max_num_horizontal_rays, m_max_num_vertical_rays, 1, params, m_resources->GetSystemBindlessResourcesStream(),
            gsl::span{ reinterpret_cast<const std::byte*>(&transform_params), sizeof(shader::RadarTransformParams) });
    }
}

void RadarRaytracer::OnFinished()
{
    AIM_SIM_PROFILE_BLOCK(__FUNCTION__);
    const uint32_t num_rays = m_max_num_horizontal_rays * m_max_num_vertical_rays;
    m_radar_targets.resize(num_rays);

    m_raytrace_service.DownloadBuffer(m_resources->GetDeviceId(), *m_radar_target_buffer, gsl::as_writable_bytes(gsl::make_span(m_radar_targets)));

    auto it = std::remove_if(
        m_radar_targets.begin(), m_radar_targets.end(),
        [&](const interface::RadarTargetPoint& item)
        { return item.m_object_id == std::numeric_limits<uint32_t>::max() || item.m_power_db < m_params.m_configuration.power_threshold; });
    m_radar_targets.erase(it, m_radar_targets.end());
}
}  // namespace aim::sim::resources
