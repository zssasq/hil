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
#include <aimotive/simulator/simulation/step_context.h>

#include <example/sensors/overlay/interface/overlay_messages.h>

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

namespace example::sensors::overlay {

///
/// @brief
///     Server side object for the overlay sensor.
///
/// @details
///     The overlay sensor is used to create overlay text on the viewport camera's image.
///     It is used to visualize additional information about the simulation.
///
/// @sa
///     OverlayMessage, OverlaySensorProxy
///
class OverlaySensor : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::OverlayMessage>
{
public:
    ///
    /// @brief
    ///     Constructor
    ///
    /// @param [in] name Name of the sensor.
    /// @param [in] simulation Interface for accessing simulation level functions.
    /// @param [in] ego_vehicle Interface for accessing ego-vehicle functions.
    ///
    OverlaySensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~OverlaySensor() override;

protected:
    void CheckConfigAndCreateLocals(const interface::InitRequest& req, interface::InitResponse& resp) override;
    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    interface::OverlayMessage CreateOverlayMessage(const aim::sim::simulation::StepContext& ctx);

    void Visualize(const std::string& layer, std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const override;
    void RegisterOnDebugVisualizer() override;

    // fake constructor for unit tests
    OverlaySensor();

private:
    std::unique_ptr<aim::sim::ISensorAPI> m_sensor_api;

private:
    void Draw2DTextOverlay(std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const;
    void Draw3DEgoOverlay(std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const;
};
}  // namespace example::sensors::overlay
