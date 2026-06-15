#pragma once

#include "components/timer_component.h"

#include <chrono>
#include "messages/cheryos/vehicle/rcore_fault_table.pb.h"

#include "common/runtime_context.h"

namespace hil {
namespace components {

using ZFaultTable = zark::cheryos::RcoreFaultTable;

struct RcoreConfig : public TimerComponentConfig {};

class RcoreComponent : public TimerComponent {
 public:
    RcoreComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const RcoreConfig&                                      config)
        : TimerComponent(rt, config) {}

    virtual ~RcoreComponent() {}

 protected:
    bool OnInit() override;

    bool OnTick(const uint64_t nano_ts) override;

    bool OnStart() override { return true; }

    bool OnStop() override { return true; }

 private:
    common::Publisher<ZFaultTable>::Ptr                    fault_table_pub_;
    std::shared_ptr<hobot::message::ProtoMsg<ZFaultTable>> fault_table_msg_;
    uint64_t                                               frame_id_{0};
};

}  // namespace components
}  // namespace hil
