#include "components/timer_component.h"

#include <thread>
#include <chrono>

#include "common/logging.h"
#include "common/runtime_context.h"
#include "common/utils.h"

namespace hil {
namespace components {

TimerComponent::TimerComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
    const TimerComponentConfig& config)
    : context_(rt), config_(config) {
    interval_ns_ = config_.interval * 1000000;
}

TimerComponent::~TimerComponent() { Stop(); }

bool TimerComponent::Start() {
    if (!OnStart()) {
        return false;
    }

    if (!enable_thread_.exchange(true)) {
        thread_ =
            std::make_unique<std::thread>(&TimerComponent::thread_work, this);
    }
    return true;
}

bool TimerComponent::Stop() {
    if (thread_ != nullptr && thread_->joinable()) {
        enable_thread_.store(false);
        thread_->join();
        thread_.reset();
    }

    OnStop();
    return true;
}

bool TimerComponent::Init() { return OnInit(); }

bool TimerComponent::OnInit() { return true; }

bool TimerComponent::OnStart() { return true; }

bool TimerComponent::OnStop() { return true; }

void TimerComponent::thread_work() {
    auto start     = std::chrono::high_resolution_clock::now();
    auto next_time = start;

    while (enable_thread_.load()) {
        try {
            OnTick(common::GetTimeNs(next_time));
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
        }

        next_time += std::chrono::nanoseconds(interval_ns_);
        std::this_thread::sleep_until(next_time);
    }
}

}  // namespace components
}  // namespace hil
