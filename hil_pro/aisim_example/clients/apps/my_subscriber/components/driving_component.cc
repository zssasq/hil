#include "driving_component.h"

namespace hil {
namespace components {

void DrivingComponent::Start() {
    LOG(INFO) << "DrivingComponent::Start()";
    m_start_time = std::chrono::system_clock::now();
    m_running    = true;
    m_thread     = std::thread(&DrivingComponent::ThreadFunction, this);
}

void DrivingComponent::Stop() {
    LOG(INFO) << "DrivingComponent::Stop()";
    m_running = false;
    if (m_thread.joinable()) {
        m_thread.join();
    }
}

void DrivingComponent::ThreadFunction() {
    LOG(INFO) << "DrivingComponent::ThreadFunction(), m_running: " << m_running;
    auto next_time = m_start_time;
    while (m_running) {
        m_task(next_time.time_since_epoch().count());  // 执行任务
        next_time += m_period;
        std::this_thread::sleep_until(next_time);
        // std::this_thread::sleep_for(m_period);  // 每次执行后休眠指定的周期
    }
}

}  // namespace components
}  // namespace hil
