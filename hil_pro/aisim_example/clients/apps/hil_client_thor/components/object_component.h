#pragma once

#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
// #include <aimotive/simulator/sensors/vehicle/interface/vehicle_messages.h>
#include <aimotive/simulator/sensors/fusion/interface/fusion_sensor_proxy.h>

#include "common/base_publisher.h"
#include "common/runtime_context.h"
#include "components/timer_component.h"

#include <ad_msg_idl/perception/perception.capnp.h>


namespace hil {
namespace components {

namespace assfi = aim::sim::sensors::fusion::interface;

struct ObjectConfig : public TimerComponentConfig {};

class ObjectComponent : public TimerComponent {

   using ObjectMsg = senseAD::msg::perception::ObjectFrame;

 public:
    ObjectComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const ObjectConfig&                                      config)
        : TimerComponent(rt, config) {}

 protected:
    bool OnInit() override;

    bool OnTick(uint64_t nano_ts) override;

 private:
    std::shared_ptr<assfi::FusionMessage>    fusion_data_ptr_;

    uint64_t count_{0};

    std::shared_ptr<hil::common::Publisher<ObjectMsg>>  fusion_pub_;
};

}  // namespace components

}  // namespace hil