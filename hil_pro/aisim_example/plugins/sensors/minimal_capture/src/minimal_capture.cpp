/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/minimal_capture/minimal_capture.h>

#include <aimotive/simulator/sensors/common/sensor_factory.h>


extern "C" {
aim::sim::SensorFactory minimal_capture_sensor_factory =
    [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
{ return std::make_unique<example::sensors::minimal_capture::MinimalCaptureSensor>(name, simulation, ego_vehicle); };
}

namespace example::sensors::minimal_capture {

MinimalCaptureSensor::MinimalCaptureSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::MinimalCaptureMessage>(
        name,
        simulation,
        ego_vehicle)
{
    EnableSubscriptions();

    m_serializer->StartListening(m_simulation->GetMainInterface());
}

MinimalCaptureSensor::~MinimalCaptureSensor()
{
    m_serializer.reset();
    m_subscription_handler.reset();
}

void MinimalCaptureSensor::Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx)
{
    s_ctx.m_msg.m_vehicle_name = m_ego_vehicle->GetName();
    s_ctx.m_msg.m_name = m_name;
    s_ctx.m_msg.m_timestamp = ctx.m_simulation_time;
}

}
