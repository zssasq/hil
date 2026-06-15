#include <generic/sensors/lidar/generic_lidar_sensor.h>

#include <aimotive/simulator/resources/lidar/config/raytracer_config_creators.h>
#include <aimotive/simulator/resources/lidar/raytracer/lidar_raytracer.h>
#include <aimotive/simulator/resources/lidar/raytracer/flash_lidar_raytracer.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/sensor_api/sensor_api.h>
#include <aimotive/simulator/sensor_api/i_actor.h>
#include <aimotive/simulator/sensor_api/i_high_level_vehicle_control.h>
#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/simulation/interface/simulation_messages.h>
#include <aimotive/simengine/common/geometry_tools.h>

namespace generic::sensors::lidar {

using namespace aim::sim;

GenericLidarSensor::GenericLidarSensor(
    std::string name,
    simulation::ISimulation* simulation,
    ego_vehicle::IEgoVehicle* ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::SensorCaptureData, LidarContext>(
          std::move(name),
          simulation,
          ego_vehicle,
          true)
    , m_sensor_api(std::make_unique<SensorAPI>(*simulation, *ego_vehicle))
{
    SIM_INFO("Generic LiDAR sensor '{}' on vehicle: '{}' created", m_name, m_sensor_api->GetEgoActor().GetName());
    EnableSubscriptions();
    m_serializer->StartListening(m_simulation->GetMainInterface());
}

GenericLidarSensor::~GenericLidarSensor()
{
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name, m_sensor_api->GetEgoActor().GetName());
    StopPacingThread();
    m_serializer.reset();
    m_subscription_handler.reset();
}

void GenericLidarSensor::CheckConfigAndCreateLocals(
    const interface::InitRequest& req,
    interface::InitResponse& resp)
{
    try
    {
        SIM_INFO("Initializing Generic LiDAR sensor: {}", m_name);

        if (m_config.update_intervals.empty())
        {
            throw AimSimException("Update intervals cannot be empty");
        }

        SIM_INFO(
            "Generic LiDAR sensor '{}' delivery settings: pacing={} send_window_us={} tcp_control={}",
            m_name,
            IsPacingEnabled() ? "on" : "off",
            GetSendWindowUs(),
            (GENERIC_LIDAR_TCP_CONTROL ? "compiled" : "disabled"));

        // 解析UDP端点
        try
        {
            m_send_endpoint = network::TcpUdpEndpoint(m_config.udp_send_to);
        }
        catch (const std::exception& e)
        {
            throw AimSimException("Invalid udp_send_to endpoint: " + std::string(e.what()));
        }

        try
        {
            m_timestamp_listen_endpoint = network::TcpUdpEndpoint(m_config.udp_timestamp_listen);
        }
        catch (const std::exception& e)
        {
            throw AimSimException("Invalid udp_timestamp_listen endpoint: " + std::string(e.what()));
        }

        // 初始化UDP sockets
        InitUdpSockets();

        // 创建raytracer
        CreateRaytracer();

        SIM_INFO("Generic LiDAR sensor '{}' initialized, sending to: {}",
                 m_name, m_send_endpoint.GetEndpoint());
    }
    catch (const AimSimException& ex)
    {
        resp.m_error_message = ex.what();
        SIM_USER_ERROR("Failed to initialize Generic LiDAR sensor: {}", ex.what());
    }
}

void GenericLidarSensor::InitUdpSockets()
{
    // 创建发送socket
    m_send_socket = m_socket_manager->CreateUdpSocket(
        m_name + "_send",
        network::TcpUdpEndpoint{"0.0.0.0:0"},  // 绑定任意端口
        [](auto) {},  // 不需要读取回调
        [this](auto, std::error_code ec) {
            SIM_SYSTEM_ERROR("Send socket error: {}", ec.message());
            m_simulation->StopSimulation("UDP send socket error");
        });

    // 某些本机运行的 LiDAR 可视化/回放工具，需要允许组播回环，否则本机发出的 239.x 组播不会被本机接收进程收到。
    // 该设置对单播发送无副作用；对组播发送可显著提升本地实时验证可用性。
    try
    {
        m_send_socket->EnableMulticastLoopback(true);
        m_send_socket->SetMulticastTTL(1);
    }
    catch (const std::exception& e)
    {
        SIM_WARNING("Failed to set multicast socket options: {}", e.what());
    }

    // 创建时间戳接收socket
    m_timestamp_socket = m_socket_manager->CreateUdpSocket(
        m_name + "_timestamp",
        m_timestamp_listen_endpoint,
        [this](auto socket) { OnTimestampReceived(socket); },
        [this](auto, std::error_code ec) {
            SIM_SYSTEM_ERROR("Timestamp socket error: {}", ec.message());
        });

    SIM_INFO("UDP sockets created - send: any, timestamp listen: {}",
             m_timestamp_listen_endpoint.GetEndpoint());
}

void GenericLidarSensor::OnTimestampReceived(std::shared_ptr<network::UdpSocket> socket)
{
    // 外部可能以 5~6us 的高频发送时间戳：只保留最新值并尽量清空 socket 缓冲，避免 backlog。
    constexpr std::size_t k_max_drain_packets = 1024;
    for (std::size_t i = 0; i < k_max_drain_packets; ++i)
    {
        auto [buffer, from] = socket->ReadPacketFrom();
        (void)from;

        if (buffer.size() == 0)
        {
            break;
        }

        if (buffer.size() < sizeof(uint64_t))
        {
            continue;
        }

        uint64_t timestamp = 0;
        std::memcpy(&timestamp, buffer.data(), sizeof(uint64_t));
        m_latest_timestamp.store(timestamp, std::memory_order_release);
    }
}

void GenericLidarSensor::CreateRaytracer()
{
    if (m_sensor_api->GetRaytraceBackend() != simulation::interface::GraphicsBackend::VULKAN)
    {
        throw AimSimException("Generic LiDAR sensor requires VULKAN raytrace backend");
    }

    if (std::holds_alternative<resources::lidar::config::interface::LidarConfig>(m_config.lidar_config))
    {
        auto& config = std::get<resources::lidar::config::interface::LidarConfig>(m_config.lidar_config);
        auto rt_config = resources::lidar::config::CreateLidarRaytracerConfig(
            m_name, config, m_config.update_intervals[0], m_config.mounting);
        m_raytracer = std::make_unique<raytracers::lidar::LidarRaytracer>(
            *m_sensor_api, std::move(rt_config), m_name + "_raytracer", m_sensor_api->GetEgoActor());
    }
    else if (std::holds_alternative<resources::lidar::config::interface::FlashLidarConfig>(m_config.lidar_config))
    {
        auto& config = std::get<resources::lidar::config::interface::FlashLidarConfig>(m_config.lidar_config);
        auto rt_config = resources::lidar::config::CreateFlashLidarRaytracerConfig(
            m_name, config, m_config.update_intervals[0], m_config.mounting);
        m_raytracer = std::make_unique<raytracers::lidar::FlashLidarRaytracer>(
            *m_sensor_api, std::move(rt_config), m_name + "_raytracer");
    }
    else
    {
        throw AimSimException("Invalid LiDAR config type");
    }
}

void GenericLidarSensor::Start()
{
    try
    {
        m_raytracer->Init();
        EnsurePacingThreadStarted();
        SIM_INFO("Generic LiDAR sensor '{}' started", m_name);
    }
    catch (const std::exception& e)
    {
        SIM_SYSTEM_ERROR("Failed to start raytracer: {}", e.what());
        m_sensor_api->StopSimulation("LiDAR raytracer init error");
    }
}

void GenericLidarSensor::Capture(simulation::StepContext& ctx, SensorContext& s_ctx)
{
    s_ctx.m_data_ready = false;
    s_ctx.m_udp_packets.clear();

    constexpr std::size_t k_packets_per_frame = 600; // ATX100 每帧固定600包（每包2个block，每block100点，共12000点）
    const std::

}
}