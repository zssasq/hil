#ifndef DRIVING_COMPONENT_H
#define DRIVING_COMPONENT_H

#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>
#include <glog/logging.h>

namespace hil {
namespace components {

class DrivingComponent {
 public:
    using Task = std::function<void(const uint64_t)>;

    DrivingComponent(std::chrono::milliseconds period, Task task)
        : m_period(period), m_task(task), m_running(false) {
        LOG(INFO) << "const";
    }

    void Start();

    void Stop();

    ~DrivingComponent() {
        LOG(INFO) << "deconst";
        Stop();
    }

 private:
    // 线程执行的函数，按照指定周期执行任务
    void ThreadFunction();

 private:
    using Duration  = std::chrono::system_clock::duration;
    using TimePoint = std::chrono::system_clock::time_point;

    std::chrono::milliseconds m_period;   // 任务执行的周期
    Task                      m_task;     // 任务函数
    std::thread               m_thread;   // 线程对象
    std::atomic<bool>         m_running;  // 控制线程运行的标志

    TimePoint m_start_time;
};
}  // namespace components
}  // namespace hil

#endif  // DRIVING_COMPONENT_H
