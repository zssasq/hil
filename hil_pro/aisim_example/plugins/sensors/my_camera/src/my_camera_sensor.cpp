#include <example/sensors/my_camera/my_camera_sensor.h>

#include <aimotive/simulator/resources/camera/camera.h>

#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/utils/formatters/formatters.h>

#include <aimotive/simengine/common/geometry_tools.h>

#include <glm/gtc/epsilon.hpp>
#include <random>

namespace example::sensors::my_camera {

namespace{
const std::string g_bounding_box_layer = "bounding_box";
}

MyCameraSensor::MyCameraSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::SensorCaptureData, MyContext>(
        name,
        simulation,
        ego_vehicle)
{
    SIM_INFO("Camera sensor '{}' on vehicle: '{}' created", m_name, m_ego_vehicle->GetName());

    EnableSubscriptions();

    m_serializer->StartListening(m_simulation->GetMainInterface());
}

MyCameraSensor::~MyCameraSensor()
{
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name, m_ego_vehicle->GetName());
    m_serializer.reset();
    m_subscription_handler.reset();

    m_camera.reset();
}

void MyCameraSensor::CheckConfigAndCreateLocals(const interface::InitRequest&, interface::InitResponse& resp)
{
    my_socket = m_socket_manager->ConnectTo("my_data_socket", 
                m_config.send_data_to, 
                [&](auto socket) {},
                [&](auto socket, std::error_code er) {
                            SIM_SYSTEM_ERROR("socket error: {}", er.message());
                            m_simulation->StopSimulation("socket error");
                    });
    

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

    if (m_config.ssrc == 0) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<uint32_t> dis(1, 0xFFFFFFFF);
        m_config.ssrc = dis(gen);
    }

    m_position = { m_config.camera_config->position.x, m_config.camera_config->position.y, m_config.camera_config->position.z };
    m_rotation = { m_config.camera_config->rotation.yaw, m_config.camera_config->rotation.pitch, m_config.camera_config->rotation.roll };
    m_rotation = glm::radians(m_rotation);

    m_local_pom = aim::sim::geometry_tools::EulerZYXToMatrix(m_rotation.x, m_rotation.y, m_rotation.z);
    m_local_pom[3] = glm::vec4{ m_position, 1.0 };

    m_camera = std::make_unique<aim::sim::resources::camera::Camera>(m_name, m_config.camera_config.value());
}

void MyCameraSensor::Start()
{
   m_camera->Start();
}

void MyCameraSensor::Capture(aim::sim::simulation::StepContext& ctx, MyContext& s_ctx)
{   
    auto& chassis_pom = m_ego_vehicle->GetGlobalReferencePom(0);
    auto actual_position = static_cast<glm::mat4x4>(chassis_pom) * m_local_pom;
    auto capture_data = m_camera->Capture(actual_position, {}, ctx.m_simulation_time);

    interface::RTPMessage msg;
    msg.sequence_number = ctx.m_simulation_time.count() / m_config.update_interval.count();;
    msg.timestamp = ctx.m_simulation_time.count();
    msg.ssrc = m_config.ssrc;
    msg.width = std::move(capture_data.m_color_image.m_width);
    msg.height = std::move(capture_data.m_color_image.m_height);
    // msg.encoding_type = std::move(capture_data.m_color_image.m_image_type);
    msg.data = std::move(capture_data.m_color_image.m_data);

    aim::sim::DoubleEndBuffer final_data(serialized_size(msg), 0);
    final_data.push_back(msg);
    // std::cout << "The size of package: " << final_data.size() << std::endl;
    s_ctx.data = std::move(final_data);

}

void MyCameraSensor::SendMsg(MyContext& context)
{
    my_socket->AsyncWrite(std::move(context.data));
}

}
