#ifndef CAN_CH_COMPONENT_H
#define CAN_CH_COMPONENT_H

#include "components/can_base_component.h"

namespace hil {
namespace components {

struct CHCANConfig : public CANConfig {};

class CHCANComponent : public CANComponent {
 public:
    CHCANComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const CHCANConfig&                                      config)
        : CANComponent(rt, config) {}

    virtual ~CHCANComponent() {}

 protected:
    bool OnTick(uint64_t nano_ts) override;

    void can_init_data(std::shared_ptr<CanData>& can_data) override;
};

}  // namespace components
}  // namespace hil

#endif  // CAN_CH_COMPONENT_H