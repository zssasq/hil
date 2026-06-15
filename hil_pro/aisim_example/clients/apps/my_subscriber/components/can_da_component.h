#ifndef CAN_DA_COMPONENT_H
#define CAN_DA_COMPONENT_H

#include "components/can_base_component.h"

namespace hil {
namespace components {

struct DACANConfig : public CANConfig {};

class DACANComponent : public CANComponent {
 public:
    DACANComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const DACANConfig&                                      config)
        : CANComponent(rt, config) {}

    virtual ~DACANComponent() {}

 protected:
    bool OnStart() override;
    bool OnStop() override;

    bool OnTick(uint64_t nano_ts) override;

    void can_init_data(std::shared_ptr<CanData>& can_data) override;

 private:
    void receive_can_msg_worker();

 private:
    std::atomic_bool             m_can_thead_running{false};
    std::unique_ptr<std::thread> m_can_thread{nullptr};
};

}  // namespace components
}  // namespace hil

#endif  // CAN_DA_COMPONENT_H