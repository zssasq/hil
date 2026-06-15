#pragma once

#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

#include <aimotive/simulator/sensors/radar/interface/radar_messages.h>
// #include <aimotive/simulator/sensors/fusion/interface/fusion_sensor_proxy.h>

#include "vehicle.hpp"
// #include "radar_type.h"

#include "common/runtime_context.h"
#include "components/timer_component.h"

using namespace senseAD::sim_proxy::data_type;

namespace hil {
namespace components {
// ========================
// Radar UDP Raw Message
// 与 HW_RADAR.cpp 完全一致
// ========================

#pragma pack(push, 1)

struct RadarObjectInfo {
    float id;
    float type;
    float length;
    float width;
    float height;
    float dx;
    float dy;
    float dh;
    float vx;
    float vy;
    float vh;
    float ax;
    float ay;
    float dynProp;
    float refPoint;
    float age;
};

struct RadarRawMessage {
    float objNum;
    RadarObjectInfo ObjList[40];
};

#pragma pack(pop)

// ========================
// Compile-time size check
// ========================

static_assert(sizeof(RadarObjectInfo) == 16 * sizeof(float),
              "RadarObjectInfo size mismatch (must be 64 bytes)");

static_assert(sizeof(RadarRawMessage) ==
                  (1 + 40 * 16) * sizeof(float),
              "RadarRawMessage size mismatch");

namespace assri = aim::sim::sensors::radar::interface;

struct RadarConfig : public TimerComponentConfig {
   //  uint16_t remote_port{48199};
   //  std::string remote_ip{"192.168.1.10"};
};

class RadarComponent : public TimerComponent {
 public:
    RadarComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const RadarConfig&                                      config)
        : TimerComponent(rt, config) {}

   ~RadarComponent() {
         if (radar_socket_ >= 0) {
            close(radar_socket_);
         }
   }

 protected:
    bool OnInit() override;

    bool OnTick(uint64_t nano_ts) override;

   //  bool OnDeinit(); 

 private:
    std::shared_ptr<assri::RadarMessage>    radar_data_ptr_;

    uint64_t count_{0};

    std::unordered_map<int, int>            F_obj_ages;

    int radar_socket_{-1};
    struct sockaddr_in remote_addr_;
};

}  // namespace components

}  // namespace hil




