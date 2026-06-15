/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <aimotive/simulator/scheduler/scheduler.h>
#include <example/driving/minimal_driving/minimal_driving.h>

#include <aimotive/simulator/sensors/common/interface/detailed_vehicle_engage_mode.h>

#include <aimotive/simulator/simulation/step_context.h>
#include <chrono>
#include <glm/trigonometric.hpp>

#include <aimotive/simulator/sensors/common/sensor_factory.h>

using namespace aim::sim;
namespace example::driving::minimal_driving {

extern "C" {
aim::sim::SensorFactory minimal_driving_factory =
    [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
{ return std::make_unique<MinimalDriving>(name, simulation, ego_vehicle); };
}


MinimalDriving::MinimalDriving([[maybe_unused]] std::string name, simulation::ISimulation* simulation, ego_vehicle::IEgoVehicle* ego_vehicle)
    : m_simulation(simulation)
    , m_ego_vehicle(ego_vehicle)
    , m_serializer(std::make_unique<Serializer>(std::move(name), *m_simulation->GetSocketManager(), [this]() { HandleInterfaceDown(); }))
{
    m_serializer->SubscribeToRequest(this, &MinimalDriving::HandleInitRequest);
    m_serializer->SubscribeToRequest(this, &MinimalDriving::HandleGetConfigRequest);

    m_serializer->StartListening(m_simulation->GetMainInterface());
}

MinimalDriving::~MinimalDriving()
{
    SIM_INFO("Destructing Minimal Driving: {}", m_name);
    if (m_serializer)
    {
        m_serializer->Close();
    }
}

network::TcpUdpEndpoint MinimalDriving::GetEndpoint() const
{
    return m_serializer->GetEndpoint();
}

void MinimalDriving::HandleInitRequest(std::shared_ptr<Connection> connection, interface::InitRequest req)
{
    if (!req.m_config)
    {
        SIM_INFO("Get minimal driving plugin: {}", m_name);
        m_init_sync.Get(connection, interface::InitResponse{});
        return;
    }

    if (req.m_config)
    {
        m_config = std::move(*req.m_config);
    }

    auto status = m_init_sync.Create(connection, interface::InitResponse{ "Double creation" });
    if (status != network::InitStatus::Uninitialized)
    {
        m_simulation->StopSimulation("Double initialization in " + m_name);
        return;
    }

    SIM_INFO("Minimal driving initialized: {}", m_name);
    interface::InitResponse resp;
    m_init_sync.Initialized(resp);
}

void MinimalDriving::HandleGetConfigRequest(std::shared_ptr<Connection> connection, interface::GetConfigRequest)
{
    SIM_INFO("Driving: {}, got GetConfigRequest", m_name);
    connection->AsyncWrite(interface::GetConfigResponse{ m_config });
}

void MinimalDriving::HandleInterfaceDown()
{
    m_simulation->StopSimulation("MinimalDriving interface down");
}

void MinimalDriving::Start()
{
    m_ego_vehicle->Activate(true, "example_driver_id");

    aim::sim::sensors::common::interface::DetailedVehicleEngageMode engage_mode;
    engage_mode.m_longitudinal.m_enabled = true;
    engage_mode.m_lateral.m_enabled = true;
    engage_mode.m_lateral.m_modifiers.m_use_turnlight = true;

    m_ego_vehicle->EngageMode(engage_mode, "example_driver_id");
}

void MinimalDriving::Drive()
{
    auto now = std::chrono::steady_clock::now().time_since_epoch().count();

    // Set acceleration to a value between -1 and 1.
    m_ego_vehicle->Accelerate(static_cast<float>(glm::sin(now)), "driver_id");

    // Steer between 30 degrees left and right
    m_ego_vehicle->Steer(30.0f * static_cast<float>(glm::sin(now)), "driver_id");

    if (now % 3000 < 1000)
    {
        // Enable left turn indicator
        m_ego_vehicle->SetLightState("left_turn_indicator", true);
        m_ego_vehicle->SetLightState("right_turn_indicator", false);
    }
    else if (now % 3000 < 2000)
    {
        // Enable right turn indicator
        m_ego_vehicle->SetLightState("right_turn_indicator", true);
        m_ego_vehicle->SetLightState("left_turn_indicator", false);
    }
    else
    {
        // Disable turn indicators
        m_ego_vehicle->SetLightState("left_turn_indicator", false);
        m_ego_vehicle->SetLightState("right_turn_indicator", false);
    }
}

void MinimalDriving::RequestCapture()
{
}

void MinimalDriving::Capture()
{
}

void MinimalDriving::Visualize() const
{
}

void MinimalDriving::Send()
{
}

std::shared_ptr<simulation::SensorStepContext> MinimalDriving::CreateSensorStepContext()
{
    auto ctx = m_simulation->GetScheduler()->GetMyContext<aim::sim::simulation::StepContext>();
    if (ctx->m_simulation_time.count() % m_config.update_interval.count() == 0)
    {
        return std::make_shared<aim::sim::simulation::SensorStepContext>();
    }

    return {};
}
}
