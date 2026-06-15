/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <example/sensors/multi_message_camera/interface/multi_message_camera_sensor_messages.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>


namespace aim::sim::resources::camera {
class Camera;
}

namespace example::sensors::multi_message_camera {


/**
 * @brief Sensor context for handling multiple types of messages
 *
 * Using DummyMessage (empty, but subscriptable message type) for compile time workaround for parent class' SendMsg function
 */
struct CameraSensorContext : public aim::sim::sensors::common::TemplateSensorContext<interface::DummyMessage>
{
    using aim::sim::sensors::common::TemplateSensorContext<interface::DummyMessage>::TemplateSensorContext;

    std::optional<interface::ColorImageMessage> m_color_msg;                ///< Color image message
    std::optional<interface::SegmentationImageMessage> m_segmentation_msg;  ///< Segmentation image message
};

/**
 * @brief Example for a sending multiple types of messages per one camera sensor
 *
 * Using interface::ColorImageMessage (subscriptable message type) as a default type for parent class'
 * Using CameraSensorContext as a unique sensor context 
 * (by default it would use a context with a single message with the previously provided (interface::ColorImageMessage) type).
 * 
 * Using custom SendMsg function to handle sending messages from the unique CameraSensorContext.
 */
class MultiMessageCameraSensor
    : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::ColorImageMessage, CameraSensorContext>
{
public:
    MultiMessageCameraSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~MultiMessageCameraSensor() override;

protected:
    void CheckConfigAndCreateLocals(const interface::InitRequest&, interface::InitResponse& resp) override;

    void Start() override;

    void RequestCapture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void SendMsg(SensorContext& context) override;

    void FillCommonMessageFields(interface::CameraMessage& msg, aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx);

protected:
    glm::vec3 m_position;
    glm::vec3 m_rotation;
    glm::mat4x4 m_local_pom;

    std::unique_ptr<aim::sim::resources::camera::Camera> m_camera;
};
}
