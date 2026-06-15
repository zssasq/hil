/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/minimal_radar/minimal_radar_sensor.h>

#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/sensor_api/sensor_api.h>
#include <aimotive/simulator/sensor_api/i_high_level_vehicle_control.h>
#include <aimotive/simulator/utils/segmentation_settings/segmentation_manager.h>
#include <aimotive/simulator/utils/formatters/formatters.h>
#include <aimotive/simulator/utils/math/math_extension.h>
#include <aimotive/simulator/utils/traffic_light_utils/traffic_light_converter.h>
#include <aimotive/simulator/utils/profiler/interface/profiler.h>

#include <aimotive/simulator/utils/simutils/gps_calculator.h>

#include <aimotive/simengine/core/mesh_node.h>
#include <aimotive/simengine/render/immediate_primitives.h>
#include <aimotive/simengine/raytrace/raytrace_service.h>
#include <aimotive/simengine/common/geometry_tools.h>

#include <aimotive/trafficlib/base/i_traffic_manager.h>
#include <aimotive/trafficlib/base/i_obstacle.h>
#include <aimotive/trafficlib/base/i_traffic_light.h>
#include <aimotive/trafficlib/base/i_vehicle.h>
#include <aimotive/trafficlib/base/i_walker.h>
#include <aimotive/trafficlib/base/i_traffic_spline.h>

#include <aimotive/trafficlib/common/common.h>

#include <glm/gtc/epsilon.hpp>
#include <glm/gtx/color_space.hpp>

namespace example::sensors::minimal_radar {

namespace {
const std::string g_targets_layer = "targets";
const std::string g_objects_layer = "objects";
const std::string g_frustum_culler_layer = "frustum_culler";
}

MinimalRadarSensor::MinimalRadarSensor(const std::string& name, aim::sim::simulation::ISimulation& simulation, aim::sim::ego_vehicle::IEgoVehicle& ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::RadarMessage>(name, &simulation, &ego_vehicle)
    , m_sensor_api(std::make_unique<aim::sim::SensorAPI>(simulation, ego_vehicle))
{
    EnableSubscriptions();

    m_serializer->StartListening(m_sensor_api->GetMainInterface());
}

MinimalRadarSensor::~MinimalRadarSensor()
{
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name, m_sensor_api->GetEgoActor().GetName());
    m_serializer.reset();
    m_subscription_handler.reset();
    m_raytracer.reset();
}

void MinimalRadarSensor::Start()
{
    if (m_raytracer)
    {
        try
        {
            m_raytracer->Init();
        } catch (const aim::sim::AimSimException& e)
        {
            SIM_SYSTEM_ERROR(e.what());
            m_sensor_api->StopSimulation("Internal minimal radar raytrace error");
        }
    }
}

void MinimalRadarSensor::CheckConfigAndCreateLocals([[maybe_unused]] const interface::InitRequest& req, interface::InitResponse& resp)
{
    SetupFromConfig(resp);
    if (resp.m_error_message.empty())
    {
        SIM_INFO("MinimalRadarSensor sensor '{}-{}' initialized with timing: {}", m_sensor_api->GetEgoActor().GetName(), m_name, m_config.update_intervals);
    }
}


void MinimalRadarSensor::Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx)
{
    AIM_SIM_PROFILE_BLOCK(__FUNCTION__);
    auto& result = s_ctx.m_msg;
    result.m_vehicle_name = m_sensor_api->GetEgoActor().GetName();
    result.m_name = m_name;
    result.m_timestamp = ctx.m_simulation_time;
    result.m_sequence_number = s_ctx.m_sequence_number;
    result.m_mounting = m_config.mounting;

    const auto sensor_pom_global = static_cast<glm::mat4x4>(m_sensor_api->GetEgoGlobalReferencePom()) * m_sensor_pom;

    if (m_raytracer)
    {
        try
        {
            m_raytracer->Update(sensor_pom_global, m_sensor_api->GetEgoActor().GetHighLevelVehicle()->GetLinearVelocity());
            auto& resources = m_raytracer->GetResources();
            auto& raytracer = static_cast<aim::sim::Raytracer&>(*m_raytracer);
            m_sensor_api->GetRaytraceServiceInterface().DispatchRaytracer(resources, raytracer);
            std::vector<example::resources::example_radar_raytracer::interface::RadarTargetPoint> radar_targets;
            m_raytracer->MoveRadarTargets(radar_targets);
            ConvertTargetsFromRaytrace(std::move(radar_targets), result.m_targets);
        } catch (const aim::sim::AimSimException& e)
        {
            SIM_SYSTEM_ERROR(e.what());
            m_sensor_api->StopSimulation("Internal radar raytrace error");
            return;
        }
    }
}


void MinimalRadarSensor::SetupFromConfig(interface::InitResponse& resp)
{
    aim::sim::api::rotation_ypr rotation = m_config.mounting.rotation;
    m_sensor_pom = aim::sim::geometry_tools::EulerZYXToMatrix(glm::radians(rotation.yaw), glm::radians(rotation.pitch), glm::radians(rotation.roll));
    auto position = m_config.mounting.position;
    m_sensor_pom[3] = glm::vec4{ position.x, position.y, position.z, 1.0 };

    SetupFrustumCuller();
    SetupRaytracer(resp);
}


void MinimalRadarSensor::SetupFrustumCuller()
{
    m_frustum_culler = std::make_unique<aim::sim::resources::ObjectFrustumCuller>(m_sensor_api->GetSpatialContainerInterface());
}

void MinimalRadarSensor::SetupRaytracer([[maybe_unused]] interface::InitResponse& resp)
{
    if (m_config.need_target_list)
    {
        example::resources::example_radar_raytracer::interface::RadarRaytracerParameters params;
        params.m_configuration = std::move(m_config.raytrace_config);
        params.m_horizontal_fov = m_config.frustum_config.horizontal_fov_deg;
        params.m_vertical_fov = m_config.frustum_config.vertical_fov_deg;
        params.m_depth_range = m_config.frustum_config.depth_range;
        m_raytracer = std::make_unique<example::resources::example_radar_raytracer::RadarRaytracer>(std::move(params), *m_sensor_api);
    }
}


void MinimalRadarSensor::ConvertTargetsFromRaytrace(
    std::vector<example::resources::example_radar_raytracer::interface::RadarTargetPoint>&& raytrace_results,
    std::vector<interface::RadarTarget>& msg_result)
{
    msg_result.reserve(raytrace_results.size());
    for (auto& point : raytrace_results)
    {
        auto& result = msg_result.emplace_back();
        result.m_object_id = point.m_object_id;
        result.m_instance_id = point.m_instance_id;
        result.m_position_m = { point.m_position_m[0], point.m_position_m[1], point.m_position_m[2] };
        result.m_velocity_mps = { point.m_velocity_mps[0], point.m_velocity_mps[1], point.m_velocity_mps[2] };
        result.m_noise_db = point.m_noise_db;
        result.m_rcs_m2 = point.m_rcs_m2;
        result.m_power_db = point.m_power_db;
        result.m_is_absolute_velocity = point.m_is_absolute_velocity;

        glm::vec3 pos = { point.m_position_m[0], point.m_position_m[1], point.m_position_m[2] };
        glm::vec3 vel = { point.m_velocity_mps[0], point.m_velocity_mps[1], point.m_velocity_mps[2] };

        result.m_distance = glm::length(pos);
        result.m_radial_speed = glm::dot(vel, pos / result.m_distance);

        auto [elevation, azimuth] = aim::sim::geometry_tools::CartesianToPolar(pos);

        result.m_azimuth = azimuth;
        result.m_elevation = elevation;
    }
}

}  // namespace example::sensors::minimal_radar
