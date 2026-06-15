#include "components/radar_component.h"

#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <ostream>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <iostream>

constexpr double PI = 3.14159265358979323846;

namespace hil {
namespace components {

inline std::map<std::string, float> objname_map_fradar = {
    {"Pedestrian", 6}, // pedestrian
    {"Car", 4}, // car
    {"Truck", 3}, // truck
    {"Trailer", 3},  // truck 
    {"Bicycle", 5},// bicyclemotorbike
    {"Motorcycle", 5} // bicycle/motorbike
};

inline float GetObjType_fradar(std::string objname) {
    auto it = objname_map_fradar.find(objname);
    if (it != objname_map_fradar.end()) {
        return it->second;
    } else {
        return 0; // other
    }
}

inline std::map<std::string, float> objheight_map = {
        {"Pedestrian", 1.7}, // pedestrian
        {"Car", 1.5}, // car
        {"Truck", 2.2}, // truck
        {"Trailer", 2.8},  // truck 
        {"Bicycle", 1.6},// bicyclemotorbike
        {"Motorcycle", 1.8} // bicycle/motorbike
};

inline float GetObjHeight(std::string objname) {
    auto it = objheight_map.find(objname);
    if (it != objheight_map.end()) {
        return it->second;
    } else {
        return 0.1; // uncretain
    }
}

inline float GetdynProp(float vx, float vy, float heading) {
    double obj_abs_v = sqrt(pow(vx, 2) + pow(vy, 2));
    if (obj_abs_v < 1) {
        return 3;
    }
    else {
        if (fabs(heading) <= PI/4) {
            return 1; // moving
        }
        else if (fabs(heading) >= 3*PI/4) {
            return 2; // oncoming
        }
        else if (PI/4 < heading && heading < 3*PI/4)
        {
            return 5; // crossing_right2left
        }
        else if (-PI/4 > heading && heading > -3*PI/4)
        {
            return 4; // crossing_left2right
        }
    }
    return 0;
}

inline float GetrefPoint(float heading) {
    // 根据目标朝向判断目标参考点
    if (fabs(heading) <= PI/4) {
        return 1; // rear
    }
    else if (fabs(heading) >= 3*PI/4) {
        return 0; // front
    }
    else if (PI/4 < heading && heading < 3*PI/4) {
        return 2; // left
    }
    else if (-PI/4 > heading && heading > -3*PI/4) {
        return 3; // right
    }
    return 0;
}

// ========================
// Init
// ========================
bool RadarComponent::OnInit() {
    radar_socket_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (radar_socket_ < 0) {
        LOG(INFO) << "[RadarUDP] Failed to create socket";
        return false;
    }
    LOG(INFO) << "[RadarUDP] socket created";

    memset(&remote_addr_, 0, sizeof(remote_addr_));
    remote_addr_.sin_family = AF_INET;
    remote_addr_.sin_port   = htons(48100);
    remote_addr_.sin_addr.s_addr = inet_addr("192.168.1.10");

    // subscribe vehicle message
    context_->CreateSubscriber<assri::RadarMessage>(
        "/radar_sensor/front_radar_f",
        [=](std::shared_ptr<assri::RadarMessage> msg) {
            radar_data_ptr_ = msg;
        });
        
    return true;
}


// ========================
// Tick
// ========================
bool RadarComponent::OnTick(uint64_t nano_ts) {

    if (!radar_data_ptr_) {
        LOG(INFO) << "Waiting, radar_ptr_ has nullptr.";
        return false;
    }

    RadarRawMessage udpmsg;
    memset(&udpmsg, 0, sizeof(udpmsg));

    for (size_t i = 0; i < radar_data_ptr_->m_objects.size(); ++i) {
        if (F_obj_ages.find(radar_data_ptr_->m_objects[i].m_id % 127) != F_obj_ages.end()) {
            // 目标已存在，更新计数器
            if (F_obj_ages[radar_data_ptr_->m_objects[i].m_id % 127] < 255) {
                F_obj_ages[radar_data_ptr_->m_objects[i].m_id % 127]++;
            }
            else {
                F_obj_ages[radar_data_ptr_->m_objects[i].m_id % 127] = 0;
            }
        } else {
            // 新目标，初始化其跟踪帧数为 1
            F_obj_ages[radar_data_ptr_->m_objects[i].m_id % 127] = 0;
        }
    }

    LOG(INFO) << "[RadarUDP] get radar size=" << radar_data_ptr_->m_objects.size();
    udpmsg.objNum = radar_data_ptr_->m_objects.size();
    for (int i = 0; i < radar_data_ptr_->m_objects.size(); ++i) {
        RadarObjectInfo& obj = udpmsg.ObjList[i];

        obj.id     = radar_data_ptr_->m_objects[i].m_id % 127;
        obj.type   = GetObjType_fradar(radar_data_ptr_->m_objects[i].m_class);

        obj.length = radar_data_ptr_->m_objects[i].m_length;
        obj.width  = radar_data_ptr_->m_objects[i].m_width;
        obj.height = GetObjHeight(radar_data_ptr_->m_objects[i].m_class);

        obj.dx = radar_data_ptr_->m_objects[i].m_obb_center_in_sensor_space.x;
        obj.dy = radar_data_ptr_->m_objects[i].m_obb_center_in_sensor_space.y;
        obj.dh = radar_data_ptr_->m_objects[i].m_obb_orientation_in_sensor_space_deg.yaw;

        obj.vx = radar_data_ptr_->m_objects[i].m_velocity_in_sensor_space.x;
        obj.vy = radar_data_ptr_->m_objects[i].m_velocity_in_sensor_space.y;
        obj.vh = 0;

        obj.ax = radar_data_ptr_->m_objects[i].m_acceleration_in_sensor_space.x;
        obj.ay = radar_data_ptr_->m_objects[i].m_acceleration_in_sensor_space.y;

        obj.dynProp  = GetdynProp(
            radar_data_ptr_->m_objects[i].m_velocity_in_sensor_space.x,
            radar_data_ptr_->m_objects[i].m_velocity_in_sensor_space.y,
            radar_data_ptr_->m_objects[i].m_obb_orientation_in_sensor_space_deg.yaw
        );
        obj.refPoint = GetrefPoint(radar_data_ptr_->m_objects[i].m_obb_orientation_in_sensor_space_deg.yaw);
        obj.age      = F_obj_ages[radar_data_ptr_->m_objects[i].m_id % 127];
    }

    // ====== 发 RadarMessage ======
    ssize_t sent = sendto(
        radar_socket_,
        &udpmsg,
        sizeof(udpmsg),
        0,
        reinterpret_cast<sockaddr*>(&remote_addr_),
        sizeof(remote_addr_)
    );

    if (sent != sizeof(udpmsg)) {
        LOG(ERROR) << "[RadarUDP] send failed, bytes=" << sent;
        return false;
    }

    // LOG(INFO) << "[RadarUDP] raw radar message sent, bytes=" << sizeof(udpmsg);
    return true;
}


}  // namespace components
}  // namespace hil
