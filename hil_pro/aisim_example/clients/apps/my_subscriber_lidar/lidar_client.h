#pragma once

#include <memory>
#include <string>
#include <atomic>
#include <thread>

#include <arpa/inet.h>
#include <queue>
#include <mutex>
#include <condition_variable>

#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_messages.h>

#include "lidar_udp_packet.h"

namespace assli = aim::sim::sensors::lidar::interface;
namespace asrli = aim::sim::resources::lidar::interface;

struct LidarClientConfig {
    std::string ip;
    uint16_t    port;
    std::string param_file;
};

class LidarClient final {
 public:
    LidarClient(const LidarClientConfig& config);
    LidarClient(LidarClient& lhs) = delete;
    ~LidarClient();

    bool Start();

    bool Stop();

    bool Push(const assli::LidarMessage& msg);

 private:
    void ThreadProcess();
    void ThreadSend();

    bool InitNetwork();

    void SendUDP(const void* data, size_t buffer_size);

    static void SendUDP(const void* data,
        size_t                      buffer_size,
        int                         sockfd,
        const sockaddr_in&          server_addr);

 private:
    LidarClientConfig config_;

    // 两个线程处理
    // 一个处理数据，一个只发送数据
    std::unique_ptr<std::thread> thread_process_{nullptr};
    std::unique_ptr<std::thread> thread_send_{nullptr};

    // network
    int         socket_fd_;
    sockaddr_in server_addr_{0};

    // 全局变量
    LidarPacket packet_buf_;

    std::queue<LidarPacket> packet_queue_;
    std::mutex              queue_mutex_;
    std::condition_variable cond_var_;
    std::atomic_bool        running_flag_{false};

    uint64_t udp_sequence_ = 0;
    uint16_t e2e_counter_  = 0;
};