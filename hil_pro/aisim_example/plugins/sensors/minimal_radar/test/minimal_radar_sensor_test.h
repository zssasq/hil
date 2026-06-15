/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/minimal_radar/minimal_radar_sensor.h>

#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/sensor_api/i_actor.h>
#include <aimotive/simulator/sensor_api/i_sensor_api.h>
#include <aimotive/simulator/sensor_api/i_high_level_vehicle_control.h>

#include <aimotive/simengine/common/spatial_container.h>
#include <aimotive/simengine/raytrace/raytrace_service.h>

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <fakeit.hpp>

using namespace fakeit;

namespace example::sensors::minimal_radar {

/// @brief Test class for MinimalRadarSensor
class TestMinimalRadarSensor : public MinimalRadarSensor, public testing::Test
{
public:
    /// @brief Constructor for TestMinimalRadarSensor
    TestMinimalRadarSensor()
        : MinimalRadarSensor()
        , m_layer_leaf{ aim::sim::debug_visualizer::LayerLeaf("radar", false, false) }
    {
        m_config.update_intervals = { aim::sim::time::Duration{ 1 } };
    }

protected:
    /// @brief Sets up the minimal radar test
    void SetUp() override;

    /// @brief Tears down the minimal radar test
    void TearDown() override;

    aim::sim::simulation::StepContext m_default_test_context{ std::chrono::time_point_cast<aim::sim::time::Duration>(aim::sim::time::SystemClock::now()),
                                                              aim::sim::time::Duration(40000) };            ///< Default test context
    Mock<aim::sim::ego_vehicle::IEgoVehicle> m_mock_ego;                                                    ///< Mock ego vehicle
    std::string m_mock_ego_name{ "mock_car" };                                                              ///< Mock ego vehicle name
    std::string m_mock_name{ "radar_sensor" };                                                              ///< Mock sensor name
    Mock<example::resources::example_radar_raytracer::IRadarRaytracer> m_mock_raytracer;                    ///< Mock raytracer
    aim::sim::debug_visualizer::LayerLeaf m_layer_leaf;                                                     ///< Layer leaf
    Mock<aim::sim::RaytracerResources> m_mock_raytracer_resources;                                          ///< Mock raytracer resources
    Mock<aim::sim::ISensorAPI> m_mock_sensor_api;                                                           ///< Mock sensor API
    Mock<aim::sim::IActor> m_mock_ego_actor;                                                                ///< Mock ego actor
    Mock<aim::sim::IRaytraceService> m_mock_raytrace_service;                                               ///< Mock raytrace service
    aim::sim::SegmentationManager m_segmentation_manager;                                                   ///< Segmentation manager
    Mock<aim::sim::IHighLevelVehicleControl> m_mock_high_level_vehicle;                                     ///< Mock high level vehicle
    Mock<aim::sim::ISpatialContainer> m_mock_spatial_container;                                             ///< Mock spatial container
    std::vector<example::resources::example_radar_raytracer::interface::RadarTargetPoint> m_radar_targets;  ///< Radar targets
};


}  // namespace example::sensors::minimal_radar
