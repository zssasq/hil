#include "driving_component.h"

namespace hil {
namespace components {

void DrivingComponent::Start() {
    //线程部分
    LOG(INFO) << "DrivingComponent::Start()";
    m_start_time = std::chrono::system_clock::now();
    m_running    = true;
    m_thread     = std::thread(&DrivingComponent::ThreadFunction, this);

    // UDP部分
    sockfd = socket(AF_INET, SOCK_DGRAM, 0); // 创建 socket
    if (sockfd < 0) {
        perror("Socket creation failed");
        return;
    }
    serverAddr.sin_family = AF_INET; // 设置服务器地址结构
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);
    if (bind(sockfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) { // 绑定
        perror("Bind failed");
        close(sockfd);
        return;
    }
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

    LOG(INFO) << "UDP Receiver started on port " << PORT << "...";

    len = sizeof(clientAddr);

    // 
    // std::shared_ptr<VehicleControlState> control_state_ = std::make_shared<VehicleControlState>();

}

void DrivingComponent::Stop() {
    // 线程部分
    LOG(INFO) << "DrivingComponent::Stop()";
    m_running = false;
    if (m_thread.joinable()) {
        m_thread.join();
    }
    // UDP部分
    close(sockfd);
}

bool DrivingComponent::ParseUdpPacket(const uint8_t* buffer, int length, UdpMsg<VehicleCmd>& msg) {
    if (length < (int)sizeof(UdpMsg<VehicleCmd>)) {
        LOG(WARNING) << "Received VehicleCmd packet too small: " << length << " bytes";
        return false;
    }

    std::memcpy(&msg, buffer, sizeof(UdpMsg<VehicleCmd>));

    // 转换网络字节序到主机字节序
    msg.msg_id = ntohs(msg.msg_id);
    msg.size = ntohs(msg.size);
    msg.seq = ntohl(msg.seq);
    msg.timestamp_ns = be64toh(msg.timestamp_ns);  // Linux特有，64位大端转主机序

    LOG(INFO) << "Parsed UdpMsg: msg_id=" << msg.msg_id << ", timestamp_ns=" << msg.timestamp_ns;
    LOG(INFO) << "  with brake command: " << msg.data.brake.command << ", throttle command: " << msg.data.throttle.command; 

    return true;
}
void DrivingComponent::ThreadFunction() {
    LOG(INFO) << "DrivingComponent::ThreadFunction(), m_running: " << m_running;
    auto next_time = m_start_time;
    while (m_running) {
        LOG(INFO) << "Driving Component Timestamp: " 
                << std::chrono::duration_cast<std::chrono::milliseconds>(next_time.time_since_epoch()).count();
        auto now = std::chrono::system_clock::now();
        if (now > next_time + std::chrono::milliseconds(100)) {
            LOG(WARNING) << "Task delay detected: "
                        << std::chrono::duration_cast<std::chrono::milliseconds>(now - next_time).count()
                        << " ms";
        }
        int cmd_acc = 0;
        int cmd_gear = 0;
        int n = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr*)&clientAddr, &len);
        if (n > 0) {
            if (clientAddr.sin_addr.s_addr == inet_addr("192.168.1.10")) {
                // LOG(INFO) << "Received from " << inet_ntoa(clientAddr.sin_addr) << ":" 
                //         << ntohs(clientAddr.sin_port) << " (" << n << " bytes) out of " << (int)sizeof(UdpMsg<VehicleCmd>);
                UdpMsg<VehicleCmd> msg;
                if (ParseUdpPacket(buffer, n, msg)) {
                    // 处理UDP数据
                    // LOG(INFO) << "Thread control_state_ ptr = " << control_state_.get();

                    // LOG(INFO) << "UDP data get in component [msg.data.throttle.command]: " << msg.data.throttle.command;
                    // LOG(INFO) << "UDP data get in component [msg.data.brake.command]: " << msg.data.brake.command;
                    // LOG(INFO) << "UDP data get in component [msg.data.steering.command]: " << msg.data.steering.command;
                    // LOG(INFO) << "UDP data get in component [msg.data.mode.HadSt]: " << msg.data.mode.HadSt;
                    if (control_state_) {
                        control_state_->SetThrottle(msg.data.throttle.command, msg.data.throttle.commandType);
                        control_state_->SetBrake(msg.data.brake.command, msg.data.brake.commandType);
                        control_state_->SetSteering(msg.data.steering.command, msg.data.steering.commandType);
                        control_state_->SetStatemachie(msg.data.mode.HadSt);
                        control_state_->SetCruiseSpd(msg.data.mode.reserved1);
                        LOG(INFO) << "control_state_ SetStatemachie: " << msg.data.mode.HadSt;
                    } else {
                        LOG(INFO) << "control_state_ is null!";
                    }
                    // m_high_level_driving->ShiftToGear(aim::sim::ego_vehicle::interface::VehicleGear::Drive);
                    // LOG(INFO) << "ParseUdpPacket postprocess done";

                } else {
                    LOG(WARNING) << "Failed to parse UDP message";
                }
            } else {
                LOG(INFO) << "Ignored packet from " << inet_ntoa(clientAddr.sin_addr);
            }
        }
        else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                LOG(INFO) << "No UDP data received, continue to next cycle, n = " << n;
            } else {
                LOG(INFO) << "Ignored packet from " << inet_ntoa(clientAddr.sin_addr);
                // perror("recvfrom failed");
            }
        }

        m_task(next_time.time_since_epoch().count());  // 执行任务
        next_time += m_period;
        std::this_thread::sleep_until(next_time);
        // std::this_thread::sleep_for(m_period);  // 每次执行后休眠指定的周期
    } 
}

}  // namespace components
}  // namespace hil
