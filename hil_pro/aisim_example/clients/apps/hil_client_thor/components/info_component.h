#pragma once

#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <aimotive/simulator/sensors/vehicle/interface/vehicle_messages.h>
// #include <aimotive/simulator/sensors/fusion/interface/fusion_sensor_proxy.h>

#include "vehicle.hpp"

// #include "common/base_publisher.h"
#include "common/runtime_context.h"
#include "components/timer_component.h"

// #include <ad_msg_idl/perception/perception.capnp.h>

// #define PORT 48201
// #define BUFFER_SIZE 1024

using namespace senseAD::sim_proxy::data_type;

namespace hil {
namespace components {

namespace assvi = aim::sim::sensors::vehicle::interface;

struct UDPPubConfig : public TimerComponentConfig {};

class UDPPubComponent : public TimerComponent {

   // using UDPPubMsg = senseAD::msg::perception::ObjectFrame;

 public:
    UDPPubComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const UDPPubConfig&                                      config)
        : TimerComponent(rt, config) {}

   ~UDPPubComponent() {
         if (udp_socket_ >= 0) {
            close(udp_socket_);
         }
   }

 protected:
    bool OnInit() override;

    bool OnTick(uint64_t nano_ts) override;

   //  bool OnDeinit(); 

 private:
    std::shared_ptr<assvi::VehicleMessage>    udp_pub_data_ptr_;

    uint64_t count_{0};

    int udp_socket_{-1};
    struct sockaddr_in remote_addr_;
};

}  // namespace components

}  // namespace hil