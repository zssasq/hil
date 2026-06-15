/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/multi_message_camera/multi_message_camera_sensor.h>

#include <aimotive/simulator/resources/camera/camera.h>

#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/utils/formatters/formatters.h>

#include <aimotive/simengine/common/geometry_tools.h>
#include <aimotive/simengine/core/engine.h>
#include <aimotive/simengine/render/render_engine.h>

#include <glm/gtc/epsilon.hpp>

namespace example::sensors::multi_message_camera {

namespace {
const std::string g_bounding_box_layer = "bounding_box";
}

MultiMessageCameraSensor::MultiMessageCameraSensor(
    std::string name,
    aim::sim::simulation::ISimulation* simulation,
    aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::ColorImageMessage, CameraSensorContext>(
        name,
        simulation,
        ego_vehicle)
{
    SIM_INFO("Camera sensor '{}' on vehicle: '{}' created", m_name, m_ego_vehicle->GetName());

    EnableSubscriptions();

    m_serializer->StartListening(m_simulation->GetMainInterface());
}

MultiMessageCameraSensor::~MultiMessageCameraSensor()
{
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name, m_ego_vehicle->GetName());
    m_serializer.reset();
    m_subscription_handler.reset();

    m_camera.reset();
}

void MultiMessageCameraSensor::CheckConfigAndCreateLocals(const interface::InitRequest&, interface::InitResponse& resp)
{
    if (!m_config.camera_config.has_value())
    {
        SIM_USER_ERROR("Camera config cannot be empty currently");
        resp.m_error_message = "camera_config is missing";
        return;
    }
    if (!glm::epsilonEqual(m_config.camera_config->distance, 0.0f, 0.0000001f))
    {
        SIM_USER_ERROR("Sensor camera distance has to be 0.0");
        resp.m_error_message = "Sensor camera distance has to be 0.0";
        return;
    }

    m_position = { m_config.camera_config->position.x, m_config.camera_config->position.y, m_config.camera_config->position.z };
    m_rotation = { m_config.camera_config->rotation.yaw, m_config.camera_config->rotation.pitch, m_config.camera_config->rotation.roll };
    m_rotation = glm::radians(m_rotation);

    m_local_pom = aim::sim::geometry_tools::EulerZYXToMatrix(m_rotation.x, m_rotation.y, m_rotation.z);
    m_local_pom[3] = glm::vec4{ m_position, 1.0 };

    m_camera = std::make_unique<aim::sim::resources::camera::Camera>(
        m_simulation, m_ego_vehicle->GetName(), m_name, m_config.update_intervals, m_config.offset, m_config.camera_config.value(), false);
}

void MultiMessageCameraSensor::Start()
{
    m_camera->Start();
}

void MultiMessageCameraSensor::RequestCapture([[maybe_unused]] aim::sim::simulation::StepContext& ctx, [[maybe_unused]] SensorContext& s_ctx)
{
    m_camera->RequestCapture();
}

/**
 * @brief Capture the simulation, fill out camera message data 
 */
void MultiMessageCameraSensor::Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx)
{
    auto& chassis_pom = m_ego_vehicle->GetGlobalReferencePom(0);
    auto actual_position = static_cast<glm::mat4x4>(chassis_pom) * m_local_pom;

    auto result = m_camera->Capture(actual_position, {}, ctx.m_simulation_time);

    if (result.m_color_image.m_data.size() != 0)
    {
        s_ctx.m_color_msg = interface::ColorImageMessage();
        FillCommonMessageFields(*s_ctx.m_color_msg, ctx, s_ctx);
        s_ctx.m_color_msg->m_color_image = std::move(result.m_color_image);
    }


    if (result.m_segmentation_image.m_data.size() != 0)
    {
        s_ctx.m_segmentation_msg = interface::SegmentationImageMessage();
        FillCommonMessageFields(*s_ctx.m_segmentation_msg, ctx, s_ctx);
        s_ctx.m_segmentation_msg->m_segmentation_image = std::move(result.m_segmentation_image);
    }
}

void MultiMessageCameraSensor::FillCommonMessageFields(interface::CameraMessage& msg, aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx)
{
    msg.m_vehicle_name = m_ego_vehicle->GetName();
    msg.m_name = m_name;
    msg.m_timestamp = ctx.m_simulation_time;
    msg.m_sequence_number = s_ctx.m_sequence_number;
}


template <typename T>
void SendIfAvailable(std::unique_ptr<aim::sim::utils::simulation_components::SubscriptionHandler>& subscription_handler, const std::optional<T>& msg)
{
    if (!msg)
    {
        return;
    }

    subscription_handler->SendToConnections(*msg);
}

/**
 * @brief Custom function to send messages, if they are available
 */
void MultiMessageCameraSensor::SendMsg(SensorContext& context)
{
    if (!this->m_subscription_handler)
    {
        return;
    }

    SendIfAvailable(this->m_subscription_handler, context.m_color_msg);
    SendIfAvailable(this->m_subscription_handler, context.m_segmentation_msg);
}

}  // namespace example::sensors::multi_message_camera
