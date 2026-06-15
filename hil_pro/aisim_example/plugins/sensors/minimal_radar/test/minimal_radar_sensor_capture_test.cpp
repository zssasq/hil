/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "minimal_radar_sensor_test.h"


using namespace fakeit;

namespace example::sensors::minimal_radar {


TEST_F(TestMinimalRadarSensor, TestCaptureWithNoTarget)
{
    aim::sim::simulation::StepContext ctx;
    ctx.m_simulation_time = std::chrono::microseconds(80000);
    auto start_time = std::chrono::time_point_cast<aim::sim::time::Duration>(aim::sim::time::SystemClock::now());
    ctx.m_system_simulation_start_time = start_time;
    m_config.update_intervals = { std::chrono::microseconds(40000) };

    SensorContext s_ctx(1);
    Capture(ctx, s_ctx);


    ASSERT_EQ(s_ctx.m_msg.m_vehicle_name, "mock_car");
    ASSERT_EQ(s_ctx.m_msg.m_name, "radar_sensor");
    ASSERT_EQ(s_ctx.m_msg.m_timestamp, std::chrono::microseconds(80000));
    ASSERT_EQ(s_ctx.m_msg.m_sequence_number, 1);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.position.x, 1.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.position.y, 2.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.position.z, 3.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.rotation.yaw, 90.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.rotation.pitch, 0.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.rotation.roll, 0.f);

    ASSERT_EQ(s_ctx.m_msg.m_targets.size(), 0);
}

TEST_F(TestMinimalRadarSensor, TestCaptureWithTarget)
{
    m_radar_targets.reserve(5);
    for (uint32_t i = 1; i < 6; ++i)
    {
        m_radar_targets.push_back(example::resources::example_radar_raytracer::interface::RadarTargetPoint{ i,
                                                                                                            2 * i,
                                                                                                            { i * 0.1f, i * 0.1f, i * 0.1f },
                                                                                                            { i * 0.1f, i * 0.1f, i * 0.1f },
                                                                                                            i * 0.1f,
                                                                                                            i * 0.1f,
                                                                                                            i * 0.1f,

                                                                                                            true });
    }

    When(Method(m_mock_raytracer, MoveRadarTargets))
        .Do([this](std::vector<example::resources::example_radar_raytracer::interface::RadarTargetPoint>& target) { target = std::move(m_radar_targets); });

    aim::sim::simulation::StepContext ctx;
    ctx.m_simulation_time = std::chrono::microseconds(80000);
    auto start_time = std::chrono::time_point_cast<aim::sim::time::Duration>(aim::sim::time::SystemClock::now());
    ctx.m_system_simulation_start_time = start_time;
    m_config.update_intervals = { std::chrono::microseconds(40000) };

    SensorContext s_ctx(0);
    Capture(ctx, s_ctx);


    ASSERT_EQ(s_ctx.m_msg.m_vehicle_name, "mock_car");
    ASSERT_EQ(s_ctx.m_msg.m_name, "radar_sensor");
    ASSERT_EQ(s_ctx.m_msg.m_timestamp, std::chrono::microseconds(80000));
    ASSERT_EQ(s_ctx.m_msg.m_sequence_number, 0);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.position.x, 1.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.position.y, 2.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.position.z, 3.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.rotation.yaw, 90.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.rotation.pitch, 0.f);
    ASSERT_FLOAT_EQ(s_ctx.m_msg.m_mounting.rotation.roll, 0.f);

    ASSERT_EQ(s_ctx.m_msg.m_targets.size(), 5);
    for (uint32_t i = 1; i < 6; ++i)
    {
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_object_id, i);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_instance_id, 2 * i);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_position_m.x, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_position_m.y, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_position_m.z, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_velocity_mps.x, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_velocity_mps.y, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_velocity_mps.z, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_noise_db, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_rcs_m2, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_power_db, i * 0.1f);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_is_absolute_velocity, true);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_distance, glm::length(glm::vec3{ i * 0.1f, i * 0.1f, i * 0.1f }));
        ASSERT_EQ(
            s_ctx.m_msg.m_targets[i - 1].m_radial_speed,
            glm::dot(glm::vec3{ i * 0.1f, i * 0.1f, i * 0.1f }, glm::vec3{ i * 0.1f, i * 0.1f, i * 0.1f } / s_ctx.m_msg.m_targets[i - 1].m_distance));

        auto [elevation, azimuth] = aim::sim::geometry_tools::CartesianToPolar(glm::vec3{ i * 0.1f, i * 0.1f, i * 0.1f });

        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_elevation, elevation);
        ASSERT_EQ(s_ctx.m_msg.m_targets[i - 1].m_azimuth, azimuth);
    }
}

}  // namespace example::sensors::minimal_radar
