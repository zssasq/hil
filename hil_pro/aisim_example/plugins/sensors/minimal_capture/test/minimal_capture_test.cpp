/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/minimal_capture/minimal_capture.h>

#include <aimotive/simulator/network/interface/socket_manager.h>
#include <aimotive/simulator/scheduler/fake_scheduler.h>
#include <aimotive/simulator/network/fake_connection.h>

#include <aimotive/simulator/utils/simutils/gps_calculator.h>

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <fakeit.hpp>


#include <iostream>

using namespace fakeit;
namespace example::sensors::minimal_capture {

/// @brief Test class for the minimal capture sensor
class TestMinimalCaptureSensor : public MinimalCaptureSensor, public testing::Test
{
public:
    /// @brief Constructor for the test class
    TestMinimalCaptureSensor()
        : MinimalCaptureSensor()
    {
    }

protected:
    /// @brief Sets up the test
    void SetUp() override;

    /// @brief Tears down the test
    void TearDown() override;

    aim::sim::simulation::StepContext m_default_test_context{ std::chrono::time_point_cast<aim::sim::time::Duration>(aim::sim::time::SystemClock::now()),
                                                              aim::sim::time::Duration(40000) };  ///< Default test context
    Mock<aim::sim::ego_vehicle::IEgoVehicle> m_mock_ego;                                          ///< Mock ego vehicle
    std::string m_mock_ego_name{ "mock_car" };                                                    ///< Mock ego vehicle name
    std::string m_mock_name{ "mock_sensor" };                                                     ///< Mock sensor name
    aim::sim::network::SocketManager m_socket_manager{ [](auto) { ASSERT_TRUE(false); } };        ///< Socket manager
    Mock<aim::sim::simulation::ISimulation> m_mock_sim;                                           ///< Mock simulation
    aim::sim::network::TcpUdpEndpoint m_endpoint;                                                 ///< TCP/UDP endpoint
    aim::sim::simulation::interface::Config m_sim_config;                                         ///< Simulation configuration
    std::shared_ptr<aim::sim::simulation::StepContext> m_context;                                 ///< Simulation context
    std::shared_ptr<aim::sim::network::FakeConnection> m_connection;                              ///< Fake connection
    aim::sim::scheduler::FakeScheduler m_fake_scheduler{ aim::sim::scheduler::FakeScheduler() };  ///< Fake scheduler
    uint32_t m_timestamp = 40000;                                                                 ///< Timestamp
};

void TestMinimalCaptureSensor::SetUp()
{
    m_sim_config.world.update_interval = aim::sim::time::Duration{ 1 };

    When(Method(m_mock_ego, GetName)).Return(m_mock_ego_name);
    m_ego_vehicle = &m_mock_ego.get();
    m_name = m_mock_name;
    m_simulation = &m_mock_sim.get();
    When(Method(m_mock_sim, GetSocketManager)).AlwaysReturn(&m_socket_manager);
    When(Method(m_mock_sim, GetMainInterface)).AlwaysReturn(m_endpoint);
    When(Method(m_mock_ego, GetName)).AlwaysReturn(m_mock_ego_name);

    m_sim_config.world.update_interval = aim::sim::time::Duration(m_timestamp);
    When(Method(m_mock_sim, GetConfig)).AlwaysReturn(m_sim_config);

    m_context = std::make_shared<aim::sim::simulation::StepContext>();
    m_context->m_simulation_time = aim::sim::time::Duration(m_timestamp);
    m_context->m_system_simulation_start_time =
        std::chrono::time_point_cast<aim::sim::time::Duration>(aim::sim::time::SystemClock::time_point(aim::sim::time::SystemClock::duration(100)));
    m_context->m_sensor_captures[{ m_mock_ego_name, m_name }] = std::make_shared<SensorContext>(0);

    When(Method(m_mock_sim, GetScheduler)).AlwaysReturn(&m_fake_scheduler);
    m_fake_scheduler.AddContext<aim::sim::simulation::StepContext>(m_context);

    m_connection = std::make_shared<aim::sim::network::FakeConnection>();
}

void TestMinimalCaptureSensor::TearDown()
{
    m_mock_sim.Reset();
    m_mock_ego.Reset();
}
}

namespace example::sensors::minimal_capture {

using namespace fakeit;

TEST_F(TestMinimalCaptureSensor, CaptureWorks)
{
    aim::sim::simulation::StepContext ctx;
    m_config.update_intervals = { std::chrono::microseconds(40000) };

    SensorContext s_ctx(0);
    Capture(ctx, s_ctx);
    const auto& msg = s_ctx.m_msg;

    ASSERT_EQ(msg.m_name, m_name);
    ASSERT_EQ(msg.m_vehicle_name, m_mock_ego_name);
}
}
