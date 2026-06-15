/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <example/sensors/minimal_capture/interface/minimal_capture_messages.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>
#include <aimotive/simulator/simulation/step_context.h>

namespace example::sensors::minimal_capture {

/// @brief Example sensor implementation which captures simple data
class MinimalCaptureSensor
    : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::MinimalCaptureMessage>
{
public:
    /// @brief Constructor for creating the minimal capture sensor
    /// @param [in] name Name of the sensor
    /// @param [in] simulation Interface for accessing simulation level functions
    /// @param [in] ego_vehicle Interface for accessing ego-vehicle functions
    MinimalCaptureSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);

    /// @brief Destructor
    ~MinimalCaptureSensor() override;

protected:
    /// @brief Calculate sensor data
    /// @note This function is called during each step to provide sensor output continuously
    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    /// @brief Fake constructor for unit tests
    MinimalCaptureSensor()
    {
    }
};

}
