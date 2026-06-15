#pragma once


#include <example/sensors/my_camera/interface/my_camera_sensor_messages.h>

#include <aimotive/simulator/sensors/common/sensor_component_base.h>



namespace aim::sim::resources::camera {
class Camera;
}

struct MyContext : public aim::sim::simulation::SensorStepContext
{
    aim::sim::DoubleEndBuffer data;
    // 添加 m_msg 成员，用于存储传感器消息
    example::sensors::my_camera::interface::SensorCaptureData m_msg;
};


namespace example::sensors::my_camera {
    
class MyCameraSensor 
    : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::SensorCaptureData, MyContext>
{
public:
    MyCameraSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~MyCameraSensor() override;

protected:
    void CheckConfigAndCreateLocals(const interface::InitRequest&, interface::InitResponse& resp) override;

    void Start() override;

    void Capture(aim::sim::simulation::StepContext& ctx, MyContext& s_ctx) override;

    void SendMsg(MyContext& context) override;

protected:
    glm::vec3 m_position;
    glm::vec3 m_rotation;
    glm::mat4x4 m_local_pom;

    std::unique_ptr<aim::sim::resources::camera::Camera> m_camera;
    std::shared_ptr<aim::sim::network::TcpSocket> my_socket;
};
    
} // namespace udp_communication::sensors::my_camera

