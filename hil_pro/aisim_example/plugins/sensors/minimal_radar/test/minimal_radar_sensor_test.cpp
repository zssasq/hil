/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "minimal_radar_sensor_test.h"


using namespace fakeit;

namespace example::sensors::minimal_radar {

void TestMinimalRadarSensor::SetUp()
{
    //Mocking high level vehicle control functions
    When(Method(m_mock_high_level_vehicle, GetLinearVelocity)).AlwaysReturn(glm::dvec3{ 0.0 });

    //Mocking ego vehicle functions
    When(Method(m_mock_ego, GetGlobalReferencePom)).AlwaysReturn(glm::mat4x4{ 0.f });
    When(Method(m_mock_ego, GetName)).AlwaysReturn(m_mock_ego_name);

    //Mocking ego actor functions
    When(Method(m_mock_ego_actor, GetName)).AlwaysReturn(m_mock_ego_name);
    When(Method(m_mock_ego_actor, GetHighLevelVehicle)).AlwaysReturn(&m_mock_high_level_vehicle.get());

    //Mocking raytracer functions
    When(Method(m_mock_raytracer, GetResources)).AlwaysReturn(m_mock_raytracer_resources.get());


    When(Method(m_mock_raytracer, MoveRadarTargets)).AlwaysDo([](std::vector<example::resources::example_radar_raytracer::interface::RadarTargetPoint>&) {});
    When(Method(m_mock_raytracer, Update)).AlwaysDo([](const glm::mat4x4&, const glm::dvec3&) {});

    //Mocking raytrace service functions
    When(Method(m_mock_raytrace_service, DispatchRaytracer)).AlwaysDo([](aim::sim::RaytracerResources&, aim::sim::Raytracer&) {});

    //Mocking sensor api functions
    When(Method(m_mock_sensor_api, GetRaytraceServiceInterface)).AlwaysReturn(m_mock_raytrace_service.get());
    When(Method(m_mock_sensor_api, GetSpatialContainerInterface)).AlwaysReturn(m_mock_spatial_container.get());
    When(Method(m_mock_sensor_api, GetEgoGlobalReferencePom)).AlwaysReturn(glm::dmat4x4{ 0.f });
    When(Method(m_mock_sensor_api, GetEgoActor)).AlwaysReturn(m_mock_ego_actor.get());

    m_config.update_intervals = { aim::sim::time::Duration{ 1 } };
    m_config.mounting.position = aim::sim::api::float3{ 1.f, 2.f, 3.f };
    m_config.mounting.rotation = aim::sim::api::rotation_ypr{ 90.f, 0.f, 0.f };
    m_ego_vehicle = &m_mock_ego.get();
    m_name = m_mock_name;
    m_raytracer = std::unique_ptr<example::resources::example_radar_raytracer::IRadarRaytracer>(&m_mock_raytracer.get());
    m_sensor_api = std::unique_ptr<aim::sim::ISensorAPI>(&m_mock_sensor_api.get());
    m_visualizer_leaves.emplace("raytracer", &m_layer_leaf);
}

void TestMinimalRadarSensor::TearDown()
{
    m_raytracer.reset();
    m_sensor_api.reset();
}


}  // namespace example::sensors::minimal_radar
