/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/sensors/common/sensor_component_base.h>
#include <aimotive/simulator/network/interface/binary_serializer.h>
#include <aimotive/simulator/network/interface/init_synchronizer.h>
#include <aimotive/simengine/render/immediate_primitives.h>
#include <example/sensors/visualizer/interface/example_visualizer_sensor_messages.h>
#include <aimotive/simulator/simulation/step_context.h>

#include <deque>

namespace aim {
namespace sim {
class Actor;
class ISensorAPI;

namespace simulation {
class ISimulation;
struct StepContext;
}  // namespace simulation
namespace ego_vehicle {
class IEgoVehicle;
}
}
}

namespace example::sensors::visualizer {

///
/// @brief
///     Server side object for the example visualizer sensor
///
/// @details
///     The visualizer or overlay sensor is used to create overlay text on the viewport camera's image
///     The overlay text displays the ego vehicle's linear velocity in the global coordinate system forward direction
///
/// @sa
///     ExampleVisualizerMessage, ExampleVisualizerProxy
///
class ExampleVisualizerSensor
    : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::ExampleVisualizerMessage>
{
public:
    ///
    /// @brief
    ///     Constructor
    ///
    /// @param [in] name Name of the sensor
    /// @param [in] simulation Interface for accessing simulation level functions
    /// @param [in] ego_vehicle Interface for accessing ego-vehicle functions
    ///
    ExampleVisualizerSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);

    /// @brief Destructor
    ~ExampleVisualizerSensor() override = default;

protected:
    /// @brief Callback for the sensor to capture data
    /// @param ctx Simulation context
    /// @param s_ctx Sensor context
    /// @note This function is called back before all world update
    void Capture(aim::sim::simulation::StepContext& step_context, SensorContext& sensor_context) override;

    /// @brief  Calculate visualization data
    /// @param [in] layer Layer name for the visualization
    /// @param [in] ip Immediate primitives object for visualization
    /// @note This function is called in every step in order to provide sensor visualization continuously
    void Visualize(const std::string& layer, std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const override;

    /// @brief Registers visualizer layer
    void RegisterOnDebugVisualizer() override;

    std::unique_ptr<aim::sim::ISensorAPI> m_sensor_api;
};
}
