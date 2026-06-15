/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use
is governed by the express license under which they were provided to you
("License"), either under End User License Agreement, or Software License
Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/async_camera/async_camera_sensor.h>

#include <aimotive/simulator/resources/camera/camera.h>
#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/utils/formatters/formatters.h>
#include <aimotive/simengine/common/geometry_tools.h>
#include <thread>
#include <random>
#include <glm/gtc/epsilon.hpp>

namespace example::sensors::async_camera {

namespace {
const std::string g_bounding_box_layer = "bounding_box";

static uint64_t      k_simulation_start_init = 0;
constexpr static int k_send_offset_max       = 4000;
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

    m_camera.reset();
    m_publisher.reset();
    m_sensor_log.reset();

    m_stop_flag.store(true);
    if (m_send_thread->joinable()) {
        m_send_thread->join();
    }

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

    m_local_pom = aim::sim::geometry_tools::EulerZYXToMatrix(
        m_rotation.x, m_rotation.y, m_rotation.z);
    m_local_pom[3] = glm::vec4{m_position, 1.0};

    m_camera = std::make_unique<aim::sim::resources::camera::Camera>(
        m_name, m_config.camera_config.value());

    m_encoder = std::make_shared<hil::common::CameraEncoder>(
        m_config.camera_config->width, m_config.camera_config->height,
        m_config.publish_config.width, m_config.publish_config.height);

    SIM_INFO("Init image encode with size: {} * {}",
        m_config.publish_config.width, m_config.publish_config.height);

    hil::common::CommunicationInitializer();
    std::string& topic = m_config.publish_config.topic;
    SIM_INFO("Init tros publisher with topic '{}'", topic);
    m_publisher = std::make_shared<hil::common::Publisher<ZImage>>(topic);
    std::string log_filename = fmt::format("/tmp/cherry_aisim/{}.csv", m_name);
    m_sensor_log             = std::make_unique<std::ofstream>(log_filename);
    SIM_INFO(
        "Camera log: {}, status: {}", log_filename, m_sensor_log->is_open());
}

void AsyncCameraSensor::Start() {
    m_camera->Start();
    *m_sensor_log << "frame,hw_time,frame_time,send_time,data_size\n";

    m_send_thread = std::make_unique<std::thread>(
        &AsyncCameraSensor::SendThreadWorker, this);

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

    auto start_default = k_simulation_start_init;
    auto value         = ctx.m_real_start_time.time_since_epoch().count();
    m_simulation_start_time.compare_exchange_strong(start_default, value);

    s_ctx.m_image_group = m_camera->CaptureNonBlocking(
        actual_position, {}, ctx.m_simulation_time);
}

/**
 * @brief Fills out sensor message in sensor context
 *
 * Runs parallel with the next Step(s)
 */
void AsyncCameraSensor::ProcessDataAsync(
    aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) {
    auto result = m_camera->ReadbackImageAsync(
        s_ctx.m_image_group, m_config.update_interval);
    auto& msg = s_ctx.m_msg;

    if (result.m_color_image.m_data.size() != 0) {
        msg.m_vehicle_name = m_ego_vehicle->GetName();
        msg.m_name         = m_name;
        msg.m_timestamp    = ctx.m_simulation_time +
                          ctx.m_system_simulation_start_time.time_since_epoch();
        msg.m_rtimestamp =
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::high_resolution_clock::now().time_since_epoch());
        msg.m_sequence_number =
            ctx.m_simulation_time.count() / m_config.update_interval.count();
        msg.m_color_image = std::move(result.m_color_image);

        SendMsgByTros(s_ctx);
    }
}

void AsyncCameraSensor::SendMsg(SensorContext& context) {}

void AsyncCameraSensor::SendMsgByTros(SensorContext& context) {
    auto  image       = &context.m_msg;
    auto& color_image = image->m_color_image;

    auto msg = m_publisher->NewMessage();

    zark::common::Header* header = msg->proto.mutable_header();
    header->set_sequence_num(image->m_sequence_number);
    header->set_frame_id(image->m_sequence_number);

    msg->proto.set_width(m_config.publish_config.width);
    msg->proto.set_height(m_config.publish_config.height);
    msg->proto.set_channel(0);
    // msg->proto.set_cam_id("");
    // camera_param
    // image_counter
    // status
    msg->proto.set_frame_id(image->m_sequence_number);
    // embed_info
    msg->proto.set_format(32);
    // step

    msg->proto.set_hw_time_stamp(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            image->m_rtimestamp)
            .count());
    msg->proto.set_time_stamp(image->m_timestamp.count() / 1000);

    // isp_param

    const auto ori_data      = color_image.m_data.data();
    const auto ori_data_size = color_image.m_data.size();

    uint8_t* encode_data = nullptr;
    auto     encode_image_size =
        m_encoder->Encode(ori_data, ori_data_size, &encode_data);

    // color_image.m_data = aim::sim::DoubleEndBuffer(encode_data,
    // encode_image_size, 0);

    hobot::message::spDataRef data = std::make_shared<hobot::message::DataRef>(
        encode_data, encode_image_size);

    msg->SetData(data);

    m_message_queue.push(msg);
}

void AsyncCameraSensor::SendThreadWorker() {
    // wait for simulation started
    while (m_simulation_start_time.load() == k_simulation_start_init) {
        std::this_thread::yield();
    }

    aim::sim::time::TimePoint next_time(
        aim::sim::time::Duration(m_simulation_start_time.load()));

    std::mt19937                    gen(std::random_device{}());
    std::uniform_int_distribution<> dis(-k_send_offset_max, k_send_offset_max);
    auto                            rand_offset = dis(gen);
    next_time += aim::sim::time::Duration(rand_offset);
    SIM_INFO("Camera Send offset {} : {} us, start {}", m_name, rand_offset,
        m_simulation_start_time.load());

    while (!m_stop_flag) {
        std::shared_ptr<ZMessage> message;
        if (m_message_queue.try_pop(message)) {
            auto send_time     = hil::common::GetCurrentTimeNs();
            auto frame_time_ns = send_time - rand_offset * 1000;

            message->proto.mutable_header()->set_timestamp_ns(frame_time_ns);
            message->proto.set_time_stamp(frame_time_ns / 1000000);
            message->proto.set_time_stamp_us(frame_time_ns / 1000);

            *m_sensor_log << message->proto.header().sequence_num() << ","
                          << message->proto.hw_time_stamp() << ","
                          << message->proto.time_stamp() << ","
                          << send_time / 1000000 << ","
                          << m_message_queue.unsafe_size() << "\n";

            m_publisher->Pub(std::move(message));
        }

        std::this_thread::sleep_until(next_time);
        next_time += m_config.update_interval;
    }
}

}  // namespace example::sensors::async_camera
