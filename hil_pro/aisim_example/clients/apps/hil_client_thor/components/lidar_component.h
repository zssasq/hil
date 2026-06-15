#pragma once

#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

#include "common/runtime_context.h"
#include "components/timer_component.h"

#include "sensors/lidar/lidar_client.h"

namespace hil {
namespace components {

struct LidarConfig : public TimerComponentConfig {};

class LidarComponent : public TimerComponent {
    using LidarMessage = assli::LidarMessage;

 public:
    LidarComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const LidarConfig&                                      config)
        : TimerComponent(rt, config) {}

 protected:
    bool OnInit() override;

    bool OnTick(uint64_t nano_ts) override;

 private:
    std::unique_ptr<LidarClient> m_lidar_client{nullptr};
};

}  // namespace components

}  // namespace hil