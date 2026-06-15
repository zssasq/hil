/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <example/sensors/simple_camera/interface/simple_camera_sensor_messages.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>


namespace aim::sim {
class ISensorAPI;
namespace resources::camera {
class Camera;
}
}

namespace example::sensors::simple_camera {

/**
 * @brief Example for a minimal camera sensor class
 *
 * Implements a camera sensor which completes the sensor capture process synchronously, using the Capture method.
 * Sends only interface::ColorImageMessage typed messages.
 */
class SimpleCameraSensor : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::ColorImageMessage>
{
public:
    SimpleCameraSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~SimpleCameraSensor() override;

protected:
    void CheckConfigAndCreateLocals(const interface::InitRequest&, interface::InitResponse& resp) override;

    void Start() override;

    void RequestCapture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;


protected:
    glm::vec3 m_position;
    glm::vec3 m_rotation;
    glm::mat4x4 m_local_pom;

    std::unique_ptr<aim::sim::ISensorAPI> m_sensor_api;

    std::unique_ptr<aim::sim::resources::camera::Camera> m_camera;
};
}
