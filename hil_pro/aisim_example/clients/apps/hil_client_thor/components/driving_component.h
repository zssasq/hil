#ifndef DRIVING_COMPONENT_H
#define DRIVING_COMPONENT_H

#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>
#include <cstring>
#include <arpa/inet.h>
#include <unistd.h>
#include <iomanip>
#include <fcntl.h>

#include "common/logging.h"
#include "vehicle.hpp"

#include <aimotive/simulator/high_level_driving/interface/high_level_driving_proxy.h>
#include <runner_application.h>
#include "common/aisim_runtime_context.h"

#define PORT 48200
#define BUFFER_SIZE 1024

using namespace senseAD::sim_proxy::data_type;

namespace hil {
namespace components {

class DrivingComponent {
 public:
    using Task = std::function<void(const uint64_t)>;

    DrivingComponent(std::chrono::milliseconds period,
                     Task task,
                     std::shared_ptr<VehicleControlState> state)
        : m_period(period), m_task(task), control_state_(state), m_running(false) {
         LOG(INFO) << "DrivingComponent Construct";
         // LOG(INFO) << "DrivingComponent control_state_ ptr = " << control_state_.get();

    }

    void Start();

    void Stop();

    bool ParseUdpPacket(const uint8_t* buffer, int length, UdpMsg<VehicleCmd>& msg);

    ~DrivingComponent() {
        LOG(INFO) << "DrivingComponent Deconst";
        Stop();
    }

 private:
    // 线程执行的函数，按照指定周期执行任务
    void ThreadFunction();

 private:
    // 线程部分
    using Duration  = std::chrono::system_clock::duration;
    using TimePoint = std::chrono::system_clock::time_point;

    std::chrono::milliseconds m_period;   // 任务执行的周期
    Task                      m_task;     // 任务函数
    std::thread               m_thread;   // 线程对象
    std::atomic<bool>         m_running;  // 控制线程运行的标志

    TimePoint m_start_time;

    // UDP部分
    int sockfd;
    sockaddr_in serverAddr{}, clientAddr{};
    unsigned char buffer[BUFFER_SIZE];
    socklen_t len;

    // 数据管理部分
    std::shared_ptr<VehicleControlState> control_state_;


};


}  // namespace components
}  // namespace hil

#endif  // DRIVING_COMPONENT_H
