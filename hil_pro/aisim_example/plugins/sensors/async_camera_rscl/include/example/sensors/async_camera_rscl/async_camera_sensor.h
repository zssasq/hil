/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use
is governed by the express license under which they were provided to you
("License"), either under End User License Agreement, or Software License
Agreement for the use of aiSim as the case may be.
*/

#pragma once
#include <fstream>
#include <atomic>

#include <example/sensors/async_camera_rscl/interface/async_camera_sensor_messages.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>
#include <aimotive/simengine/render/image_data.h>

namespace aim::sim::resources::camera {
class Camera;
}

namespace hil::common {
class CameraEncoder;
class GpuEncoder;
};

namespace example::sensors::async_camera_rscl {

class RsclSender;
// struct ImageMessage;

enum class FrameType : uint8_t { PB = 1, I = 2 };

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
    FrameType                                      m_frame_type;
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

    void Capture(
        aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void ProcessDataAsync(
        aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void SendMsg(SensorContext& context) override;

 private:
    std::unique_ptr<RsclSender> m_rscl_sender;

 protected:
    glm::vec3   m_position;
    glm::vec3   m_rotation;
    glm::mat4x4 m_local_pom;

    std::unique_ptr<aim::sim::resources::camera::Camera> m_camera;

    std::unique_ptr<hil::common::GpuEncoder> m_encoder;

    std::unique_ptr<std::ofstream> m_sensor_log;

    std::atomic_uint64_t m_simulation_start_time;
};
}  // namespace example::sensors::async_camera_rscl
