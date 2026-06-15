/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use
is governed by the express license under which they were provided to you
("License"), either under End User License Agreement, or Software License
Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <example/sensors/async_camera/interface/async_camera_sensor_messages.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>

#include <aimotive/simengine/render/image_data.h>

namespace aim::sim::resources::camera {
class Camera;
}

namespace example::sensors::async_camera {

///
/// @brief
///     Async camera senor context
///
/// @details
///     This struct will hold the data for all the images retrieved from GPU.
///
struct AsyncCameraSensorContext
    : public aim::sim::sensors::common::TemplateSensorContext<
          interface::ColorImageMessage> {
    using aim::sim::sensors::common::TemplateSensorContext<
        interface::ColorImageMessage>::TemplateSensorContext;

    aim::sim::ImageGroup<aim::sim::ImageGroupData> m_image_group;
};

/**
 * @brief Example for a async camera sensor class
 *
 * Implements a camera sensor which completes filling out the context async, in
 * parallel with the next Step(s)
 */
class AsyncCameraSensor
    : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest,
          interface::GetConfigRequest,
          interface::ColorImageMessage,
          AsyncCameraSensorContext> {
 public:
    AsyncCameraSensor(std::string           name,
        aim::sim::simulation::ISimulation*  simulation,
        aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~AsyncCameraSensor() override;

 protected:
    void CheckConfigAndCreateLocals(
        const interface::InitRequest&, interface::InitResponse& resp) override;

    void Start() override;

    void RequestCapture(
        aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void Capture(
        aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void ProcessDataAsync(
        aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

 protected:
    glm::vec3   m_position;
    glm::vec3   m_rotation;
    glm::mat4x4 m_local_pom;

    std::unique_ptr<aim::sim::resources::camera::Camera> m_camera;
};
}  // namespace example::sensors::async_camera
