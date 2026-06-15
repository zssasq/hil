#pragma once

#include <generic/sensors/lidar/interface/generic_lidar_sensor_messages.h>
#include <aimotive/simulator/sensors/common/sensor_component_base.h>
#include <aimotive/simulator/resources/lidar/raytracer/lidar_raytracer_base.h>
#include <aimotive/simulator/sensor_api/i_sensor_api.h>
#include <aimotive/simulator/network/interface/udp_socket.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <chrono>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace generic::sensors::lidar {

// 传感器上下文
struct LidarContext : public aim::sim::sensors::common::TemplateSensorContext<interface::SensorCaptureData>
{
    using aim::sim::sensors::common::TemplateSensorContext<interface::SensorCaptureData>::TemplateSensorContext;
    std::vector<aim::sim::DoubleEndBuffer> m_udp_packets;
    bool m_data_ready = false;
};

class GenericLidarSensor : public aim::sim::sensors::common::AsyncInitSensor<
    interface::InitRequest,
    interface::GetConfigRequest,
    interface::SensorCaptureData,
    LidarContext>
{
public:
    GenericLidarSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~GenericLidarSensor() override;

protected:
    void CheckConfigAndCreateLocals(const interface::InitRequest& req, interface::InitResponse& resp) override;
    void Start() override;
    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;
    void SendMsg(SensorContext& context) override;

private:
    void InitUdpSockets();
    void CreateRaytracer();
    void ConvertToATX100Format(
        const aim::sim::raytracers::lidar::CaptureResult& result,
        std::deque<aim::sim::DoubleEndBuffer>& out_packets,
        bool is_odd_frame,
        uint8_t parity_counter,
        std::int64_t frame_duration_us);
    void OnTimestampReceived(std::shared_ptr<aim::sim::network::UdpSocket> socket);

    struct PacedPacket
    {
        aim::sim::DoubleEndBuffer payload;
        std::chrono::steady_clock::time_point send_at{};
        std::uint64_t generation{};
    };

    void EnsurePacingThreadStarted();
    void StopPacingThread();
    void EnqueuePacedFrame(std::deque<aim::sim::DoubleEndBuffer>& packets, std::int64_t send_window_us);
    void PacingThreadMain();

protected:
    std::unique_ptr<aim::sim::ISensorAPI> m_sensor_api;
    std::unique_ptr<aim::sim::raytracers::lidar::ILidarRaytracer> m_raytracer;

    // UDP sockets
    std::shared_ptr<aim::sim::network::UdpSocket> m_send_socket;
    std::shared_ptr<aim::sim::network::UdpSocket> m_timestamp_socket;
    aim::sim::network::TcpUdpEndpoint m_send_endpoint;
    aim::sim::network::TcpUdpEndpoint m_timestamp_listen_endpoint;

    // 时间戳 (原子变量，接收线程更新，Capture线程读取)
    std::atomic<uint64_t> m_latest_timestamp{0};
    // 将 simulation_time(us) 映射到 epoch(us) 的锚点：epoch = anchor + sim_time。
    // 目的：避免使用 wall-clock（2ms 时间戳）直接作为每帧基准导致跨帧时间戳重叠/倒退。
    bool m_epoch_anchor_initialized = false;
    uint64_t m_epoch_anchor_us = 0;

    // 序列号计数器
    uint32_t m_udp_sequence = 0;

    // 奇偶帧标志
    bool m_is_odd_frame = false;

    // 待发送的 UDP 数据包（一个 frame 内 600 包）
    std::deque<aim::sim::DoubleEndBuffer> m_pending_packets;
    std::int64_t m_frame_start_time_us = 0;

    // 实车 parity 字节高位行为：6bit 计数器（0..63）占 bits[7:2]，每发送完一对偶/奇帧递增一次
    uint8_t m_parity_counter = 0;

    // UDP pacing（可选）：把 600 包均匀铺在 send_window_us 内发送，避免 10ms tick burst 导致的可视化“拖影/粘连”
    std::thread m_pacing_thread;
    std::mutex m_pacing_mutex;
    std::condition_variable m_pacing_cv;
    std::deque<PacedPacket> m_pacing_queue;
    std::uint64_t m_pacing_generation = 0;
    bool m_pacing_stop = false;
};

} // namespace generic::sensors::lidar
