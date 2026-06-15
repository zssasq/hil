/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <example/sensors/zero_copy_camera/interface/zero_copy_camera_sensor_messages.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>


namespace aim::sim::resources::camera {
class Camera;
}

namespace example::sensors::zero_copy_camera {

/**
 * @brief Example for a sending a camera message without copying the image data
 * 
 * Using custom SendMsg function to handle sending messages without copying the image data
 */
class ZeroCopyCameraSensor
    : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::ColorImageMessage>
{
public:
    ZeroCopyCameraSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~ZeroCopyCameraSensor() override;

protected:
    void CheckConfigAndCreateLocals(const interface::InitRequest&, interface::InitResponse& resp) override;

    void Start() override;

    void RequestCapture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void SendMsg(SensorContext& context) override;


protected:
    glm::vec3 m_position;
    glm::vec3 m_rotation;
    glm::mat4x4 m_local_pom;

    std::unique_ptr<aim::sim::resources::camera::Camera> m_camera;
};
}
