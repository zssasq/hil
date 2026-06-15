#include "components/info_component.h"

#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

// #include <ad_msg_idl/perception/perception.capnp.h>
// #include "perception.capnp.h"
#include <ostream>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <iostream>


namespace hil {
namespace components {

bool UDPPubComponent::OnInit() {
    // 创建 UDP socket
    udp_socket_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_socket_ < 0) {
        std::cerr << "Failed to create UDP socket\n";
        return false;
    }
    memset(&remote_addr_, 0, sizeof(remote_addr_));
    remote_addr_.sin_family = AF_INET;
    remote_addr_.sin_port = htons(48190);
    remote_addr_.sin_addr.s_addr = inet_addr("192.168.1.10");

    // LOG(INFO) << "UDP publisher initialized\n";

    // subscribe vehicle message
    context_->CreateSubscriber<assvi::VehicleMessage>(
        "/vehicle_sensor/vehicle_sensor",
        [=](std::shared_ptr<assvi::VehicleMessage> msg) {
            std::atomic_store(&udp_pub_data_ptr_, msg);
            // LOG(INFO) << "Fusion Msg, frame: " << *msg;
        });
    // LOG(INFO) << "VehicleMessage CreateSubscriber initialized\n";

    return true;
}

GearCommand ConvertVehicleGearToGearCommand(aim::sim::ego_vehicle::interface::VehicleGear vg) {
    switch (vg) {
        case aim::sim::ego_vehicle::interface::VehicleGear::Unknown:     return GearNone;
        case aim::sim::ego_vehicle::interface::VehicleGear::Park:        return GearPark;
        case aim::sim::ego_vehicle::interface::VehicleGear::Reverse:     return GearReverse;
        case aim::sim::ego_vehicle::interface::VehicleGear::Drive:       return GearDrive;
        case aim::sim::ego_vehicle::interface::VehicleGear::Neutral:     return GearNeutral;
        case aim::sim::ego_vehicle::interface::VehicleGear::EngineBrake: return GearNone;
        default:
            // throw std::invalid_argument("Invalid VehicleGear value");
            return GearNone;
    }
}

bool UDPPubComponent::OnTick(uint64_t nano_ts) {
    if (!udp_pub_data_ptr_) {
        LOG(INFO) << "Waiting, vehicle message aka udp_pub_data_ptr_ has nullptr.";
        return false;
    }
    auto vehicl_sensor = std::atomic_load(&udp_pub_data_ptr_);
    LOG(INFO) << "get vehicle speed: " << vehicl_sensor->m_vehicle_state.m_vehicle_speed_mps << ", nano_ts=" << nano_ts;

    count_++;

    static float last_steering_angle = 0.0f;
    float steering_angle{0};

    // 构造发送数据
    VehicleReport report{};
    report.chassis.driverSeatbelt = 0;
    report.chassis.hoodStatus = 0;
    report.chassis.passengerSeatbelt = 0;
    report.chassis.standStill = fabs(vehicl_sensor->m_vehicle_state.m_vehicle_speed_mps) < 0.01;
    report.chassis.vehicleMps = vehicl_sensor->m_vehicle_state.m_vehicle_speed_mps;
    report.chassis.wheelSpeedFl = vehicl_sensor->m_vehicle_state.m_wheels[0].m_linear_speed;
    report.chassis.wheelSpeedFr = vehicl_sensor->m_vehicle_state.m_wheels[1].m_linear_speed;
    report.chassis.wheelSpeedRr = vehicl_sensor->m_vehicle_state.m_wheels[2].m_linear_speed;
    report.chassis.wheelSpeedRl = vehicl_sensor->m_vehicle_state.m_wheels[3].m_linear_speed;
    report.gear.actual = ConvertVehicleGearToGearCommand(vehicl_sensor->m_vehicle_state.m_gear);
    // LOG(INFO) << "get m_gear: " << vehicl_sensor->m_vehicle_state.m_gear;
    report.gear.command = ConvertVehicleGearToGearCommand(vehicl_sensor->m_vehicle_state.m_gear);
    if (last_steering_angle != 0.0f && vehicl_sensor->m_vehicle_state.m_steer_angle_rad == 0.0f) {
        LOG(WARNING) << "Invlid steer angle";
    } else {
        last_steering_angle = vehicl_sensor->m_vehicle_state.m_steer_angle_rad;
    }
    steering_angle = last_steering_angle;

    report.steering.angleActual = steering_angle * 57.3;
    LOG(INFO) << "report.steering.angleActual: " << steering_angle << " & " << report.steering.angleActual;
    // LOG(INFO) << "wheel 0 rad: " << vehicl_sensor->m_vehicle_state.m_wheels[0].m_angle_rad;
    // LOG(INFO) << "wheel 1 rad: " << vehicl_sensor->m_vehicle_state.m_wheels[1].m_angle_rad;
    // LOG(INFO) << "wheel 2 rad: " << vehicl_sensor->m_vehicle_state.m_wheels[2].m_angle_rad;
    // LOG(INFO) << "wheel 3 rad: " << vehicl_sensor->m_vehicle_state.m_wheels[3].m_angle_rad;
    report.steering.angleCommand = steering_angle * 57.3;
    report.steering.angleRotspd = vehicl_sensor->m_vehicle_state.m_steer_angle_rate;

    report.imu.accelX = vehicl_sensor->m_vehicle_state.m_longitudinal_acceleration_mpss;
    LOG(INFO) << "report.imu.accelX: " << report.imu.accelX;
    report.imu.accelY = vehicl_sensor->m_vehicle_state.m_lateral_acceleration_mpss;
    report.chassis.yawRate = vehicl_sensor->m_vehicle_state.m_yaw_rate_rps; // use fuellevel as yawrate

    UdpMsg<VehicleReport> udp_msg{};
    udp_msg.header       = 0xEE;
    udp_msg.version      = 0x01;
    udp_msg.reserved[0]  = 0;
    udp_msg.reserved[1]  = 0;
    udp_msg.msg_id       = 0x01;
    udp_msg.size         = sizeof(VehicleReport);
    udp_msg.seq          = static_cast<uint32_t>(count_);
    udp_msg.timestamp_ns = nano_ts;
    udp_msg.data         = report;

    // 3. 发送 UDP 包
    ssize_t sent_size = sendto(
        udp_socket_,
        &udp_msg,
        sizeof(udp_msg),
        0,
        reinterpret_cast<struct sockaddr*>(&remote_addr_),
        sizeof(remote_addr_)
    );

    if (sent_size != sizeof(udp_msg)) {
        LOG(INFO) << "[UDP] Failed to send packet. Sent bytes: " << sent_size << "\n";
    } else {
        LOG(INFO) << "[UDP] Sent VehicleReport, seq: " << udp_msg.seq
                  << ", ts: " << udp_msg.timestamp_ns << "\n";
    }

    return true;
}

}  // namespace components
}  // namespace hil
