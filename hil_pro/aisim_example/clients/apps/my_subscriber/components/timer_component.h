#pragma once

#include "components/base_component.h"

#include <stdint.h>
#include <thread>
#include <any>
#include <atomic>
#include <iostream>

namespace hil {

namespace common {
class RuntimeContext;

}  // namespace common

namespace components {

struct TimerComponentConfig {
    uint64_t interval;
};

class TimerComponent : public BaseComponent {
 public:
    TimerComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const TimerComponentConfig&                             config);

    virtual ~TimerComponent();

    bool Init() override;

    bool virtual Start() override;

    bool virtual Stop() override;

 protected:
    bool virtual OnInit() override;

    bool virtual OnStart() override;

    bool virtual OnTick(const uint64_t nano_ts) = 0;

    bool virtual OnStop() override;

    std::shared_ptr<hil::common::RuntimeContext> context_;
    const TimerComponentConfig&                  config_;

 private:
    std::unique_ptr<std::thread> thread_{nullptr};
    std::atomic_bool             enable_thread_{false};
    uint64_t                     interval_ns_{0};

 private:
    void thread_work();
};

}  // namespace components
}  // namespace hil
