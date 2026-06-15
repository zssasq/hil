/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/sensor_api/i_actor.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>
#include <example/sensors/minimal_radar/interface/minimal_radar_messages.h>
#include <aimotive/simulator/network/interface/binary_serializer.h>
#include <aimotive/simulator/network/interface/init_synchronizer.h>
#include <aimotive/simulator/utils/random/random.h>
#include <aimotive/simulator/utils/time/interface/time.h>

#include <aimotive/simulator/resources/common/frustum_culling/object_frustum_culler.h>
// TODO: this should not be included here
#include <example/resources/example_radar_raytracer/example_radar_raytracer.h>
#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/utils/api_types/interface/primitive_compound_type_nlohmann_serializers.h>

#include <random>
#include <vector>

namespace aim::sim {
class ISensorAPI;
}

namespace aim::sim::simulation {
class ISimulation;
}

namespace aim::sim::ego_vehicle {
class IEgoVehicle;
}

namespace example::sensors::minimal_radar {

/// @brief Minimal radar sensor class
class MinimalRadarSensor : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::RadarMessage>
{
public:
    /// @brief Constructor for creating the minimal radar sensor
    /// @param [in] name Name of the sensor
    /// @param [in] simulation Interface for accessing simulation level functions
    /// @param [in] ego_vehicle The ego vehicle, where the radar sensor will be attached
    MinimalRadarSensor(const std::string& name, aim::sim::simulation::ISimulation& simulation, aim::sim::ego_vehicle::IEgoVehicle& ego_vehicle);

    /// @brief Destructor
    ~MinimalRadarSensor() override;


    /// @brief Fake constructor for the unit test
    MinimalRadarSensor() = default;

    ///
    /// \brief
    ///     Initializes the sensor after everything is loaded
    ///
    void Start() override;

protected:
    /// @brief Check the configuration and create the local objects
    /// @param req The init request
    /// @param resp The init response
    void CheckConfigAndCreateLocals(const interface::InitRequest& req, interface::InitResponse& resp) override;

    /// @brief Calculate sensor data
    /// @param ctx Simulation context
    /// @param s_ctx Sensor context
    /// @note This function is called during each step to provide sensor output continuously
    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

protected:
    /// @brief Setup the sensor from the configuration
    void SetupFromConfig(minimal_radar::interface::InitResponse& resp);

    /// @brief Setup the frustum culler
    void SetupFrustumCuller();

    /// @brief Setup the raytracer
    void SetupRaytracer(minimal_radar::interface::InitResponse& resp);

    /// @brief Converts the raytrace results to the message format
    void ConvertTargetsFromRaytrace(
        std::vector<example::resources::example_radar_raytracer::interface::RadarTargetPoint>&& raytrace_results,
        std::vector<interface::RadarTarget>& msg_result);

    glm::mat4x4 m_sensor_pom;  ///< Sensor's position and orientation matrix

    std::unique_ptr<aim::sim::ISensorAPI> m_sensor_api;  ///< Sensor API

    std::unique_ptr<example::resources::example_radar_raytracer::IRadarRaytracer> m_raytracer;  ///< Raytracer
    std::unique_ptr<aim::sim::resources::ObjectFrustumCuller> m_frustum_culler;                 ///< Frustum culler
};

}  // namespace
