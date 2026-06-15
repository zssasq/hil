/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use
is governed by the express license under which they were provided to you
("License"), either under End User License Agreement, or Software License
Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/async_camera_rscl/async_camera_sensor.h>
#include <example/sensors/async_camera_rscl/rscl_sender.h>

#include <aimotive/simulator/resources/camera/camera.h>

#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/utils/formatters/formatters.h>
#include <aimotive/simulator/utils/math/math_tools.h>

#include <aimotive/simengine/core/engine.h>
#include <aimotive/simengine/render/render_engine.h>

#include <glm/gtc/epsilon.hpp>

#include "common/camera_encode.h"
#include "common/gpu_encode.h"

namespace example::sensors::async_camera_rscl {

namespace {
static uint64_t k_simulation_start_init = 0;
}  // namespace

AsyncCameraSensor::AsyncCameraSensor(std::string name,
    aim::sim::simulation::ISimulation*           simulation,
    aim::sim::ego_vehicle::IEgoVehicle*          ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest,
          interface::GetConfigRequest,
          interface::ColorImageMessage,
          AsyncCameraSensorContext>(name, simulation, ego_vehicle),
      m_simulation_start_time(k_simulation_start_init) {
    SIM_INFO("Async camera sensor '{}' on vehicle: '{}' created", m_name,
        m_ego_vehicle->GetName());

    EnableSubscriptions();

    m_serializer->StartListening(m_simulation->GetMainInterface());
}

AsyncCameraSensor::~AsyncCameraSensor() {
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name,
        m_ego_vehicle->GetName());
    m_serializer.reset();
    m_subscription_handler.reset();

    m_rscl_sender.reset();

    m_camera.reset();
    m_sensor_log.reset();

    SIM_INFO("Sensor {} stopped.", m_name);
}

void AsyncCameraSensor::CheckConfigAndCreateLocals(
    const interface::InitRequest&, interface::InitResponse& resp) {
    if (!m_config.camera_config.has_value()) {
        SIM_USER_ERROR("Camera config cannot be empty currently");
        resp.m_error_message = "camera_config is missing";
        return;
    }
    if (!glm::epsilonEqual(
            m_config.camera_config->distance, 0.0f, 0.0000001f)) {
        SIM_USER_ERROR("Sensor camera distance has to be 0.0");
        resp.m_error_message = "Sensor camera distance has to be 0.0";
        return;
    }
    if (m_config.publish_config.width == 0) {
        m_config.publish_config.width = m_config.camera_config->width;
    }
    if (m_config.publish_config.height == 0) {
        m_config.publish_config.height = m_config.camera_config->height;
    }

    m_position = {m_config.camera_config->position.x,
        m_config.camera_config->position.y, m_config.camera_config->position.z};
    m_rotation = {m_config.camera_config->rotation.yaw,
        m_config.camera_config->rotation.pitch,
        m_config.camera_config->rotation.roll};
    m_rotation = glm::radians(m_rotation);

    m_local_pom = aim::sim::utils::EulerZYXToMatrix(
        m_rotation.x, m_rotation.y, m_rotation.z);
    m_local_pom[3] = glm::vec4{m_position, 1.0};

    auto render_gpu_id =
        m_config.camera_config->render_properties.gpu_id.value_or(0);
    auto encode_gpu_id = m_config.publish_config.gpu_id.value_or(render_gpu_id);
    m_encoder          = std::make_unique<hil::common::GpuEncoder>(
        m_config.camera_config->width, m_config.camera_config->height,
        m_config.publish_config.width, m_config.publish_config.height, 10,
        encode_gpu_id);

    SIM_INFO("Init image encode with size: {} * {}, gpu: {}",
        m_config.publish_config.width, m_config.publish_config.height,
        encode_gpu_id);

    m_camera =
        std::make_unique<aim::sim::resources::camera::Camera>(m_simulation,
            m_ego_vehicle->GetName(), m_name, m_config.update_intervals,
            m_config.offset, m_config.camera_config.value(), false);

    // Create RSCL sender for encoding and publishing
    RsclSender::Config sender_config;
    sender_config.src_width  = m_config.camera_config->width;
    sender_config.src_height = m_config.camera_config->height;
    sender_config.width      = m_config.publish_config.width;
    sender_config.height     = m_config.publish_config.height;
    sender_config.topic      = m_config.publish_config.topic;
    sender_config.name       = m_name;

    m_rscl_sender = std::make_unique<RsclSender>(sender_config);

    std::string& topic = m_config.publish_config.topic;
    SIM_INFO("Init rscl publisher with topic '{}'", topic);

    // std::string log_filename = fmt::format("/tmp/cherry_aisim/{}.csv",
    // m_name);
    // m_sensor_log             = std::make_unique<std::ofstream>(log_filename);
    // SIM_INFO(
    //     "Camera log: {}, status: {}", log_filename, m_sensor_log->is_open());
}

void AsyncCameraSensor::Start() {
    m_camera->Start();
    // *m_sensor_log << "frame,hw_time,frame_time,send_time,data_size\n";

    // Start RSCL sender thread
    // m_rscl_sender->Start(
    //     m_config.update_intervals.front(), m_simulation_start_time);

    SIM_INFO("Sensor {} started.", m_name);
}

/**
 * @brief Capture the simulation data
 *
 * Capture function is awaited by the corresponding Step
 */
void AsyncCameraSensor::Capture(
    aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) {
    auto& chassis_pom     = m_ego_vehicle->GetGlobalReferencePom(0);
    auto  actual_position = static_cast<glm::mat4x4>(chassis_pom) * m_local_pom;

    s_ctx.m_image_group = m_camera->CaptureNonBlocking(
        actual_position, {}, ctx.m_simulation_time);

    if (s_ctx.m_sequence_number == 0) {
        auto value = ctx.m_system_simulation_start_time.time_since_epoch().count();
        SIM_INFO("sync sim start time: {}, {}", value, s_ctx.m_sequence_number);
        m_rscl_sender->NotifyStart(value);
    }
    
}

/**
 * @brief Fills out sensor message in sensor context
 *
 * Runs parallel with the next Step(s)
 */
void AsyncCameraSensor::ProcessDataAsync(
    aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) {
    auto result = m_camera->ReadbackImageAsync(
        s_ctx.m_image_group, ctx.m_simulation_time);
    auto& msg = s_ctx.m_msg;

    if (result.m_color_image.m_data.size() != 0) {
        msg.m_vehicle_name = m_ego_vehicle->GetName();
        msg.m_name         = m_name;
        msg.m_timestamp    = ctx.m_simulation_time +
                          ctx.m_system_simulation_start_time.time_since_epoch();
        msg.m_rtimestamp =
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::high_resolution_clock::now().time_since_epoch());
        msg.m_sequence_number = s_ctx.m_sequence_number;

        msg.m_width  = result.m_color_image.m_width;
        msg.m_height = result.m_color_image.m_height;

        auto delay = (msg.m_rtimestamp - ctx.m_system_simulation_start_time.time_since_epoch()) - ctx.m_simulation_time;

        uint8_t* encode_data = nullptr;
        bool     is_i_frame{false};

        // auto img_data =
        // std::make_shared<aim::sim::DoubleEndBuffer>(std::move(result.m_color_image));
        auto t0 = aim::sim::time::Now();
        auto img_data          = std::move(result.m_color_image);
        auto encode_image_size = m_encoder->Encode(img_data.m_data.data(),
            img_data.m_data.size(), &encode_data, &is_i_frame);

        msg.m_frame_type = is_i_frame + 1;
        msg.m_data =
            std::vector<uint8_t>(encode_data, encode_data + encode_image_size);
        
        auto es = aim::sim::time::Now() - t0;
        SIM_INFO("Sensor {}: read delay {}, encode_time {}, sim_time {}.", m_name, delay, es, ctx.m_simulation_time);

        // msg.m_frame_type = 2;
        // msg.m_data = std::vector<uint8_t>(img_data.m_data.begin(),
        // img_data.m_data.end());

        // auto msg_ptr = std::make_shared<interface::ColorImageMessage>(msg);
        // m_rscl_sender->AsyncPublish(msg_ptr);
    }
}

void AsyncCameraSensor::SendMsg(SensorContext& context) {
    // auto msg_ptr
    // =std::make_shared<interface::ColorImageMessage>(context.m_msg);
    // m_rscl_sender->AsyncPublish(msg_ptr);
    
    auto delay = std::chrono::system_clock::now().time_since_epoch() - context.m_msg.m_timestamp;
    m_rscl_sender->Publish(context.m_msg);
    SIM_INFO("Sensor {}: send delay: {}", m_name, delay);
}

}  // namespace example::sensors::async_camera_rscl
