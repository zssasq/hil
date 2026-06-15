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

#include <algorithm>
#include <atomic>
#include <array>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <limits>
#include <mutex>
#include <string>
#include <vector>

#ifndef GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
// 由 CMake target_compile_definitions 注入：
// - 交付版插件：GENERIC_LIDAR_ENABLE_DEBUG_FEATURES=0
// - Debug版插件：GENERIC_LIDAR_ENABLE_DEBUG_FEATURES=1
#define GENERIC_LIDAR_ENABLE_DEBUG_FEATURES 1
#endif

namespace
{

#if GENERIC_LIDAR_TCP_CONTROL
extern "C" int TcpThreadInit(void);

void StartTcpControlPlaneOnce(const std::optional<std::string>& bind_ip) noexcept
{
    static std::once_flag once;
    static std::string effective_bind_ip;

    std::call_once(once, [&]() {
        if (bind_ip.has_value() && !bind_ip->empty())
        {
#if defined(_WIN32)
            const int rc = ::_putenv_s("TCP_THREAD_SERVER_IP", bind_ip->c_str());
            if (rc != 0)
            {
                SIM_WARNING("[GenericLiDAR][TCP] _putenv_s(TCP_THREAD_SERVER_IP) failed (rc={})", rc);
            }
#else
            if (::setenv("TCP_THREAD_SERVER_IP", bind_ip->c_str(), 1) != 0)
            {
                SIM_WARNING(
                    "[GenericLiDAR][TCP] setenv(TCP_THREAD_SERVER_IP) failed (errno={} msg='{}')",
                    errno,
                    std::strerror(errno));
            }
#endif
        }

        const char* env_ip = ::getenv("TCP_THREAD_SERVER_IP");
        effective_bind_ip = (env_ip != nullptr && env_ip[0] != '\0') ? env_ip : "0.0.0.0";

        (void)TcpThreadInit();
        SIM_INFO("[GenericLiDAR][TCP] Control-plane server started (bind_ip='{}', port=51007)", effective_bind_ip);
    });

    if (bind_ip.has_value() && !bind_ip->empty() && effective_bind_ip != bind_ip.value())
    {
        SIM_WARNING(
            "[GenericLiDAR][TCP] bind_ip mismatch: already started with '{}' but config requested '{}'; keeping '{}'",
            effective_bind_ip,
            bind_ip.value(),
            effective_bind_ip);
    }
}
#endif  // GENERIC_LIDAR_TCP_CONTROL

inline bool IsCaptureOrderDiagEnabled() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DIAG_CAPTURE_ORDER");
    if (!env || env[0] == '\0')
    {
        return false;
    }
    return !(env[0] == '0' && env[1] == '\0');
#else
    return false;
#endif
}

inline std::uint64_t CaptureOrderDiagMaxFrames() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DIAG_CAPTURE_ORDER_MAX");
    if (!env || env[0] == '\0')
    {
        return 5;
    }

    char* end = nullptr;
    const unsigned long val = std::strtoul(env, &end, 10);
    if (end == env)
    {
        return 5;
    }
    return static_cast<std::uint64_t>(val);
#else
    return 0;
#endif
}

enum class AzimuthBaseMode
{
    Fixed,          // 30°~150°（实车口径）
    PatternMedian,  // 从 scanning pattern 的最终 azimuth 反推基准角（取每 step 的中位数）
    PatternCh0,     // 从 scanning pattern 的最终 azimuth 反推基准角（取 channel0）
};

inline AzimuthBaseMode GetAzimuthBaseMode() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    static const AzimuthBaseMode mode = []() -> AzimuthBaseMode {
        const char* env = std::getenv("GENERIC_LIDAR_AZIMUTH_MODE");
        if (!env || env[0] == '\0')
        {
            return AzimuthBaseMode::Fixed;
        }
        if (std::strcmp(env, "fixed") == 0)
        {
            return AzimuthBaseMode::Fixed;
        }
        if (std::strcmp(env, "pattern_median") == 0)
        {
            return AzimuthBaseMode::PatternMedian;
        }
        if (std::strcmp(env, "pattern_ch0") == 0 || std::strcmp(env, "pattern") == 0)
        {
            return AzimuthBaseMode::PatternCh0;
        }
        return AzimuthBaseMode::Fixed;
    }();
    return mode;
#else
    return AzimuthBaseMode::Fixed;
#endif
}

inline const char* AzimuthBaseModeToString(AzimuthBaseMode mode) noexcept
{
    switch (mode)
    {
    case AzimuthBaseMode::Fixed:
        return "fixed";
    case AzimuthBaseMode::PatternMedian:
        return "pattern_median";
    case AzimuthBaseMode::PatternCh0:
        return "pattern_ch0";
    default:
        return "unknown";
    }
}

inline bool IsDebugDumpEnabled() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_DUMP");
    if (!env || env[0] == '\0')
    {
        return false;
    }
    return !(env[0] == '0' && env[1] == '\0');
#else
    return false;
#endif
}

inline bool IsTailReserved1Enabled() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    // DataTail.reserved1 在不同数据源（实车/其他仿真器）中语义不一致；
    // 为便于对齐外部解码/可视化工具口径，允许通过环境变量一键置零。
    const char* env = std::getenv("GENERIC_LIDAR_TAIL_RESERVED1");
    if (!env || env[0] == '\0')
    {
        return true; // 保持历史行为
    }
    return !(env[0] == '0' && env[1] == '\0');
#else
    return true;
#endif
}

inline std::uint64_t DebugDumpMaxFrames() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_DUMP_MAX");
    if (!env || env[0] == '\0')
    {
        return 1;
    }

    char* end = nullptr;
    const unsigned long val = std::strtoul(env, &end, 10);
    if (end == env)
    {
        return 1;
    }
    return static_cast<std::uint64_t>(val);
#else
    return 0;
#endif
}

inline std::uint64_t DebugDumpMaxPoints() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_DUMP_POINTS_MAX");
    if (!env || env[0] == '\0')
    {
        return 0;
    }

    char* end = nullptr;
    const unsigned long val = std::strtoul(env, &end, 10);
    if (end == env)
    {
        return 0;
    }
    return static_cast<std::uint64_t>(val);
#else
    return 0;
#endif
}

inline const char* DebugDumpDir() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_DUMP_DIR");
    if (!env || env[0] == '\0')
    {
        return "/tmp";
    }
    return env;
#else
    return "/tmp";
#endif
}

inline std::int64_t GetSendWindowUs() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_SEND_WINDOW_US");
    if (!env || env[0] == '\0')
    {
        return 85000;
    }

    char* end = nullptr;
    const long long val = std::strtoll(env, &end, 10);
    if (end == env || val <= 0)
    {
        return 85000;
    }
    return static_cast<std::int64_t>(val);
#else
    return 85000;
#endif
}

inline bool IsPacingEnabled() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    // 默认保持旧行为（10ms tick burst）；需要时显式开启以贴近实车节奏
    const char* env = std::getenv("GENERIC_LIDAR_PACING");
    if (!env || env[0] == '\0')
    {
        return false;
    }
    return !(env[0] == '0' && env[1] == '\0');
#else
    // 交付版：强制启用 pacing，确保 600 包在 85ms 内发完（为域控预留 15ms 计算时间）
    return true;
#endif
}

inline std::int16_t EncodeMotorSpeed(std::int64_t frame_duration_us, bool is_odd_frame) noexcept
{
    // Motor Speed：有符号整型，单位 0.125°/s。
    // 这里按“基准角扫角范围 120° 在一帧周期（10Hz=0.1s）内完成”的等速模型生成：
    //   speed_deg_per_s = 120° / (frame_duration_us / 1e6)
    //   motor_speed = speed_deg_per_s / 0.125 = 960e6 / frame_duration_us
    //
    // 注意：send_window_us（例如 85ms）是链路发送窗口/域控计算预算，不应影响“点云采样时刻”的物理扫角速度。
    // Date&Time/Timestamp 覆盖完整帧周期（B.2/B.3），Motor Speed 也需与帧周期自洽，否则 Δt·ω 会引入水平抖动，
    // 且在 ROI（Δt(n) 差异更敏感）更容易表现为闪烁/锯齿。
    constexpr std::uint64_t k_scale = 960000000ULL;
    const std::uint64_t denom = static_cast<std::uint64_t>(std::max<std::int64_t>(1, frame_duration_us));
    std::uint64_t abs_val = (k_scale + (denom / 2ULL)) / denom;  // round
    if (abs_val > static_cast<std::uint64_t>(std::numeric_limits<std::int16_t>::max()))
    {
        abs_val = static_cast<std::uint64_t>(std::numeric_limits<std::int16_t>::max());
    }

    const std::int16_t signed_val = static_cast<std::int16_t>(abs_val);
    return is_odd_frame ? static_cast<std::int16_t>(-signed_val) : signed_val;
}

enum class E2ECrcMode
{
    None,
    Ieee,       // CRC-32/ISO-HDLC（reflected）
    AutosarP4,  // CRC-32/AUTOSAR（MSB-first）
    SeqXor,     // 诊断占位：保证非零且随包变化
};

inline E2ECrcMode GetE2ECrcMode() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    static const E2ECrcMode mode = []() -> E2ECrcMode {
        const char* env = std::getenv("GENERIC_LIDAR_E2E_CRC_MODE");
        if (!env || env[0] == '\0')
        {
            return E2ECrcMode::None;
        }
        if (std::strcmp(env, "none") == 0)
        {
            return E2ECrcMode::None;
        }
        if (std::strcmp(env, "ieee") == 0)
        {
            return E2ECrcMode::Ieee;
        }
        if (std::strcmp(env, "autosar_p4") == 0)
        {
            return E2ECrcMode::AutosarP4;
        }
        if (std::strcmp(env, "seq_xor") == 0)
        {
            return E2ECrcMode::SeqXor;
        }
        return E2ECrcMode::None;
    }();
    return mode;
#else
    return E2ECrcMode::None;
#endif
}

inline std::uint32_t Crc32Ieee(const std::uint8_t* data, std::size_t len) noexcept
{
    // CRC-32/ISO-HDLC（IEEE 802.3），reflected polynomial 0xEDB88320
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < len; ++i)
    {
        crc ^= static_cast<std::uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b)
        {
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

inline std::uint32_t Crc32AutosarP4(const std::uint8_t* data, std::size_t len) noexcept
{
    // CRC-32/AUTOSAR，MSB-first polynomial 0xF4ACFB13
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < len; ++i)
    {
        crc ^= static_cast<std::uint32_t>(data[i]) << 24;
        for (int b = 0; b < 8; ++b)
        {
            if (crc & 0x80000000u)
            {
                crc = (crc << 1) ^ 0xF4ACFB13u;
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

inline bool IsDebugFixedDistanceEnabled() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_FIXED_DISTANCE");
    if (!env || env[0] == '\0')
    {
        return false;
    }
    return !(env[0] == '0' && env[1] == '\0');
#else
    return false;
#endif
}

inline float DebugFixedDistanceMeters() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_FIXED_DISTANCE_M");
    if (!env || env[0] == '\0')
    {
        return 10.0f;
    }
    return static_cast<float>(std::atof(env));
#else
    return 10.0f;
#endif
}

inline bool IsDebugChannelDistanceEnabled() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_CHANNEL_DISTANCE");
    if (!env || env[0] == '\0')
    {
        return false;
    }
    return !(env[0] == '0' && env[1] == '\0');
#else
    return false;
#endif
}

inline float DebugChannelDistanceBaseMeters() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_CHANNEL_DISTANCE_BASE_M");
    if (!env || env[0] == '\0')
    {
        return 5.0f;
    }
    return static_cast<float>(std::atof(env));
#else
    return 5.0f;
#endif
}

inline float DebugChannelDistanceStepMeters() noexcept
{
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
    const char* env = std::getenv("GENERIC_LIDAR_DEBUG_CHANNEL_DISTANCE_STEP_M");
    if (!env || env[0] == '\0')
    {
        return 0.1f;
    }
    return static_cast<float>(std::atof(env));
#else
    return 0.1f;
#endif
}

#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
struct CaptureOrderDiag
{
    std::size_t scanning_pattern_size = 0;
    std::size_t lidar_data_size = 0;
    std::uint32_t pattern_id_min = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t pattern_id_max = 0;
    std::size_t pattern_id_out_of_range = 0;
    std::size_t pattern_id_non_monotonic = 0;
    std::int64_t pattern_id_minus_index0 = 0;
    std::size_t pattern_id_minus_index0_mismatch = 0;
    std::size_t unique_pattern_id = 0;
    std::size_t duplicate_pattern_id = 0;
    std::size_t zero_distance = 0;
    std::size_t invalid_object_id = 0;
};

CaptureOrderDiag ComputeCaptureOrderDiag(const aim::sim::raytracers::lidar::CaptureResult& result)
{
    CaptureOrderDiag diag{};

    const auto& scanning = result.m_scanning_pattern.get();
    diag.scanning_pattern_size = scanning.size();
    diag.lidar_data_size = result.m_lidar_data.size();

    if (result.m_lidar_data.empty())
    {
        return diag;
    }

    std::vector<std::uint8_t> seen;
    if (diag.scanning_pattern_size > 0 && diag.scanning_pattern_size <= 5'000'000)
    {
        seen.assign(diag.scanning_pattern_size, 0);
    }

    std::uint32_t prev_pattern_id = result.m_lidar_data.front().m_pattern_id;
    diag.pattern_id_minus_index0 = static_cast<std::int64_t>(prev_pattern_id);

    for (std::size_t i = 0; i < result.m_lidar_data.size(); ++i)
    {
        const auto& point = result.m_lidar_data[i];
        const std::uint32_t pid = point.m_pattern_id;

        diag.pattern_id_min = std::min(diag.pattern_id_min, pid);
        diag.pattern_id_max = std::max(diag.pattern_id_max, pid);

        if (i > 0 && pid < prev_pattern_id)
        {
            ++diag.pattern_id_non_monotonic;
        }
        prev_pattern_id = pid;

        const std::int64_t delta = static_cast<std::int64_t>(pid) - static_cast<std::int64_t>(i);
        if (delta != diag.pattern_id_minus_index0)
        {
            ++diag.pattern_id_minus_index0_mismatch;
        }

        if (!seen.empty())
        {
            if (pid < diag.scanning_pattern_size)
            {
                if (seen[pid] != 0U)
                {
                    ++diag.duplicate_pattern_id;
                }
                else
                {
                    ++diag.unique_pattern_id;
                }
                seen[pid] = 1U;
            }
            else
            {
                ++diag.pattern_id_out_of_range;
            }
        }

        if (point.m_distance <= 0.0f)
        {
            ++diag.zero_distance;
        }

        if (point.m_object_id == std::numeric_limits<std::uint32_t>::max())
        {
            ++diag.invalid_object_id;
        }
    }

    if (seen.empty())
    {
        diag.unique_pattern_id = 0;
        diag.duplicate_pattern_id = 0;
    }

    return diag;
}
#endif  // GENERIC_LIDAR_ENABLE_DEBUG_FEATURES

inline bool TryGmTime(std::time_t t, std::tm& out_tm) noexcept
{
#if defined(_WIN32)
    return ::gmtime_s(&out_tm, &t) == 0;
#else
    return ::gmtime_r(&t, &out_tm) != nullptr;
#endif
}

inline uint8_t ClampToU8(int value) noexcept
{
    if (value < 0)
    {
        return 0;
    }
    if (value > 255)
    {
        return 255;
    }
    return static_cast<uint8_t>(value);
}

std::array<uint8_t, 6> MakeUtcDateTimeBytesFromEpochSec(uint64_t epoch_sec) noexcept
{
    const std::time_t utc_sec = static_cast<std::time_t>(epoch_sec);
    std::tm utc_tm{};
    if (!TryGmTime(utc_sec, utc_tm))
    {
        return {};
    }

    // 客户口径：Date&Time 的 year 字段按 tm_year（year since 1900），2026 -> 126 -> 0x7E
    return {
        ClampToU8(utc_tm.tm_year),
        ClampToU8(utc_tm.tm_mon + 1), // tm_mon: 0..11
        ClampToU8(utc_tm.tm_mday),
        ClampToU8(utc_tm.tm_hour),
        ClampToU8(utc_tm.tm_min),
        ClampToU8(utc_tm.tm_sec),
    };
}

} // namespace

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

#if GENERIC_LIDAR_TCP_CONTROL
        // Windows 交付场景：即使 sensor config 未提供该字段，也需要可通过环境变量/默认值启动 TCP 控制面。
        StartTcpControlPlaneOnce(m_config.tcp_thread_server_ip);
#endif  // GENERIC_LIDAR_TCP_CONTROL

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

    constexpr std::size_t k_packets_per_frame = 600;

    const std::int64_t now_us = ctx.m_simulation_time.count();
    const std::int64_t update_interval_us = m_raytracer->GetBaseConfig().m_update_interval.count();
    const std::int64_t send_window_us_raw = GetSendWindowUs();
    const std::int64_t send_window_us = (update_interval_us > 0)
                                            ? std::clamp(send_window_us_raw, std::int64_t{1}, update_interval_us)
                                            : std::max<std::int64_t>(std::int64_t{1}, send_window_us_raw);
    const bool is_capture_step = (update_interval_us > 0) && (now_us % update_interval_us == 0);

    if (is_capture_step)
    {
        // pacing 模式下，后台线程负责均匀发包；若上一帧仍在发送，先等待其完成，避免跨帧/半帧丢失。
        if (IsPacingEnabled() && m_pacing_thread.joinable())
        {
            std::lock_guard<std::mutex> lk(m_pacing_mutex);
            if (!m_pacing_queue.empty())
            {
                return;
            }
        }

        // 非 pacing：如果上一帧仍有未发送的包，先一次性 flush，避免进入新帧时清空导致残帧。
        if (!m_pending_packets.empty())
        {
            s_ctx.m_udp_packets.reserve(m_pending_packets.size());
            while (!m_pending_packets.empty())
            {
                s_ctx.m_udp_packets.push_back(std::move(m_pending_packets.front()));
                m_pending_packets.pop_front();
            }
            s_ctx.m_data_ready = !s_ctx.m_udp_packets.empty();
            return;
        }

		        try
		        {
		            // 执行光线追踪
		            raytracers::lidar::LidarSimulationParameters params;
	            params.m_simulation_time = ctx.m_simulation_time;
	            params.m_ego_pom = static_cast<glm::mat4x4>(m_sensor_api->GetEgoGlobalReferencePom());
	            params.m_ego_linear_velocity = glm::dvec3(0.0);
            params.m_ego_angular_velocity = glm::dvec3(0.0);

            if (auto* high_level_vehicle = m_ego_vehicle->GetEgoActor()->GetHighLevelVehicle())
            {
                params.m_ego_linear_velocity = high_level_vehicle->GetLinearVelocityGlobal();
                params.m_ego_angular_velocity = high_level_vehicle->GetAngularVelocityGlobal();
            }

            m_raytracer->StepSimulation(params);
            m_sensor_api->GetRaytraceServiceInterface().DispatchRaytracer(*m_raytracer);

            if (!m_raytracer->IsDataReady())
            {
                return;
            }

            auto result = m_raytracer->Capture();

#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
            if (IsCaptureOrderDiagEnabled())
            {
                static std::atomic<std::uint64_t> s_diag_frame{0};
                const std::uint64_t diag_idx = s_diag_frame.fetch_add(1, std::memory_order_relaxed);
                const std::uint64_t diag_max = CaptureOrderDiagMaxFrames();
                if (diag_max > 0 && diag_idx < diag_max)
                {
                    const auto diag = ComputeCaptureOrderDiag(result);
                    SIM_INFO(
                        "[Diag][GenericLiDAR] capture#{} odd={} lidar_data={} scanning_pattern={} "
                        "pattern_id[min..max]=[{}..{}] non_mono={} out_of_range={} "
                        "delta0={} delta0_mismatch={} unique={} dup={} zero_dist={} invalid_obj={}",
                        diag_idx,
                        m_is_odd_frame ? 1 : 0,
                        diag.lidar_data_size,
                        diag.scanning_pattern_size,
                        diag.pattern_id_min,
                        diag.pattern_id_max,
                        diag.pattern_id_non_monotonic,
                        diag.pattern_id_out_of_range,
                        diag.pattern_id_minus_index0,
                        diag.pattern_id_minus_index0_mismatch,
                        diag.unique_pattern_id,
                        diag.duplicate_pattern_id,
                        diag.zero_distance,
                        diag.invalid_object_id);

                    // 诊断目的：定性 m_pattern_id 是否等价于“pattern 文件中的 step-major/channel-minor 下标”。
                    // 若 aiSim 在内部对 scanning pattern 做了排序（例如按时间/角度），则：
                    // - m_pattern_id 仍可用于索引 scanning_pattern，但 pid/100、pid%100 不再对应真实 (step,channel)
                    // - 需要改用 scanning_pattern[pid].m_id（即 LaserId）做分桶映射。
                    const auto& scanning = result.m_scanning_pattern.get();
                    constexpr std::uint32_t k_channels_per_step = 100U;
                    constexpr std::uint32_t k_steps_per_frame = 1200U;
                    constexpr std::uint32_t k_points_per_cycle = k_channels_per_step * k_steps_per_frame; // 120000

                    const std::size_t check_n = std::min<std::size_t>(result.m_lidar_data.size(), 4096);
                    std::size_t pid_oob = 0;
                    std::size_t pid_eq_laser_id = 0;
                    std::size_t pid_mod_eq_laser_id_mod = 0;
                    for (std::size_t i = 0; i < check_n; ++i)
                    {
                        const std::uint32_t pid = result.m_lidar_data[i].m_pattern_id;
                        if (pid >= scanning.size())
                        {
                            ++pid_oob;
                            continue;
                        }

                        const std::uint32_t laser_id = scanning[pid].m_id;
                        if (laser_id == pid)
                        {
                            ++pid_eq_laser_id;
                        }
                        if ((laser_id % k_points_per_cycle) == (pid % k_points_per_cycle))
                        {
                            ++pid_mod_eq_laser_id_mod;
                        }
                    }

                    SIM_INFO(
                        "[Diag][GenericLiDAR] map_check: check_n={} pid_oob={} pid==laser_id={} pid%N==laser_id%N={} N={}",
                        check_n,
                        pid_oob,
                        pid_eq_laser_id,
                        pid_mod_eq_laser_id_mod,
                        k_points_per_cycle);

                    // 在 CaptureResult 原始顺序上做一次“内部连续性”统计（不依赖 UDP 映射），用于判断：
                    // - 如果这里已经很不连续（diff_mean 大），说明问题主要来自 raytracer 输出/场景本身；
                    // - 如果这里连续但 PCAP 里不连续，说明问题主要来自 ConvertToATX100Format 的映射/封包顺序。
                    struct ContinuityStats
                    {
                        std::size_t total = 0;
                        std::size_t nonzero = 0;
                        std::size_t diff_cnt = 0;
                        std::size_t big_cnt = 0;
                        double diff_sum = 0.0;
                    };

                    constexpr double k_big_jump_m = 5.0;
                    std::array<double, k_channels_per_step> prev_dist_m{};
                    prev_dist_m.fill(0.0);

                    auto calc_cycle = [&](std::uint32_t cycle_index) -> ContinuityStats {
                        ContinuityStats st{};
                        prev_dist_m.fill(0.0);
                        for (const auto& point : result.m_lidar_data)
                        {
                            const std::uint32_t pid = point.m_pattern_id;
                            if (pid / k_points_per_cycle != cycle_index)
                            {
                                continue;
                            }

                            const std::uint32_t local = pid % k_points_per_cycle;
                            const std::size_t ch = static_cast<std::size_t>(local % k_channels_per_step);

                            const double d = static_cast<double>(point.m_distance);
                            st.total += 1;
                            if (d > 0.0)
                            {
                                st.nonzero += 1;
                            }

                            const double prev = prev_dist_m[ch];
                            if (prev > 0.0 && d > 0.0)
                            {
                                const double delta = std::abs(d - prev);
                                st.diff_sum += delta;
                                st.diff_cnt += 1;
                                if (delta >= k_big_jump_m)
                                {
                                    st.big_cnt += 1;
                                }
                            }
                            prev_dist_m[ch] = d;
                        }
                        return st;
                    };

                    auto summarize_cycle = [&](std::uint32_t cycle_index, const ContinuityStats& st) -> std::string {
                        const double diff_mean = (st.diff_cnt > 0) ? (st.diff_sum / static_cast<double>(st.diff_cnt)) : -1.0;
                        const double big_ratio = (st.diff_cnt > 0) ? (static_cast<double>(st.big_cnt) / static_cast<double>(st.diff_cnt)) : -1.0;
                        const double nonzero_ratio = (st.total > 0) ? (static_cast<double>(st.nonzero) / static_cast<double>(st.total)) : -1.0;

                        return "cycle" + std::to_string(cycle_index) +
                               " diff_mean_m=" + std::to_string(diff_mean) +
                               " diff_cnt=" + std::to_string(st.diff_cnt) +
                               " big_ratio=" + std::to_string(big_ratio) +
                               " nonzero_ratio=" + std::to_string(nonzero_ratio);
                    };

                    const auto st0 = calc_cycle(0);
                    const auto st1 = calc_cycle(1);
                    SIM_INFO(
                        "[Diag][GenericLiDAR] capture_continuity big_jump_m={} {} {}",
                        k_big_jump_m,
                        summarize_cycle(0, st0),
                        summarize_cycle(1, st1));

                    auto log_pid_mapping = [&](const char* tag, std::uint32_t pid) {
                        if (scanning.empty())
                        {
                            SIM_INFO("[Diag][GenericLiDAR] {} pid={} (scanning_pattern empty)", tag, pid);
                            return;
                        }
                        if (pid >= scanning.size())
                        {
                            SIM_INFO("[Diag][GenericLiDAR] {} pid={} (OOB, scanning_pattern={})", tag, pid, scanning.size());
                            return;
                        }

                        const auto& laser = scanning[pid];
                        const std::uint32_t laser_id = laser.m_id;
                        SIM_INFO(
                            "[Diag][GenericLiDAR] {} pid={} laser_id={} pid(step,ch)=({},{}) laser_id(step,ch)=({},{}) az_idx={} t={} az={} el={}",
                            tag,
                            pid,
                            laser_id,
                            pid / k_channels_per_step,
                            pid % k_channels_per_step,
                            laser_id / k_channels_per_step,
                            laser_id % k_channels_per_step,
                            laser.m_azimuth_index,
                            laser.m_time_offset,
                            laser.m_azimuth,
                            laser.m_elevation);
                    };

                    if (!result.m_lidar_data.empty())
                    {
                        log_pid_mapping("pid0", result.m_lidar_data.front().m_pattern_id);
                        log_pid_mapping("pid_last", result.m_lidar_data.back().m_pattern_id);
                    }
                    log_pid_mapping("pid_min", diag.pattern_id_min);
                    log_pid_mapping("pid_max", diag.pattern_id_max);
                }
            }
#endif  // GENERIC_LIDAR_ENABLE_DEBUG_FEATURES

            // frame 起始时间（用于发送窗口）
            m_frame_start_time_us = now_us;

            // 偶/奇帧共用同一 parity_counter；奇帧结束后递增一次（0..63循环）
	            const bool is_odd_frame = m_is_odd_frame;
	            const uint8_t parity_counter_snapshot = m_parity_counter;

	            ConvertToATX100Format(result, m_pending_packets, is_odd_frame, parity_counter_snapshot, update_interval_us);

	            // 时间戳注入（逐包递增）：
	            // - 默认：600 包在 85ms 内发完（可通过 GENERIC_LIDAR_SEND_WINDOW_US 覆盖）；发送节奏由下方调度逻辑控制。
	            // - 为贴近实车：每个 UDP 包的 DataTail.timestamp/us + Date&Time 需逐包递增且自洽。
	            // - 注意：SendMsg 可能被调度延迟（甚至跨 frame 交叠），因此这里在生成包后立即写入时间戳，
	            //         避免“后续 frame 影响上一 frame 的时间戳基准”的竞态。
                const uint64_t sim_now_us_u64 = static_cast<uint64_t>(std::max<std::int64_t>(0, now_us));

                if (!m_epoch_anchor_initialized)
                {
                    uint64_t anchor_epoch_us = m_latest_timestamp.load(std::memory_order_acquire);
                    if (anchor_epoch_us < sim_now_us_u64)
                    {
                        anchor_epoch_us = 0ULL;
                    }
                    if (anchor_epoch_us == 0ULL)
                    {
                        const auto now = std::chrono::system_clock::now().time_since_epoch();
                        const auto now_epoch_us = std::chrono::duration_cast<std::chrono::microseconds>(now).count();
                        if (now_epoch_us > 0)
                        {
                            anchor_epoch_us = static_cast<uint64_t>(now_epoch_us);
                        }
                    }

                    if (anchor_epoch_us >= sim_now_us_u64)
                    {
                        m_epoch_anchor_us = anchor_epoch_us - sim_now_us_u64;
                        m_epoch_anchor_initialized = true;
                    }
                }

	            if (m_epoch_anchor_initialized)
	            {
                    const uint64_t frame_base_epoch_us = m_epoch_anchor_us + sim_now_us_u64;
	                // Date&Time/Timestamp 表征“点云数据包的绝对时间（to）”（协议附录B），应覆盖完整帧周期（10Hz=0.1s）。
	                // 发送侧可在 85ms 内发完数据包，但 payload 时间戳仍按 100ms 帧周期递增，以便解码端（外部解码/可视化工具）
	                // 在做 Δt·ω 等时间相关修正时保持与帧率一致。
	                const uint64_t frame_duration_us_u64 = static_cast<uint64_t>(std::max<std::int64_t>(1, update_interval_us));
	                constexpr uint64_t k_packets_per_frame_u64 = 600ULL;

	                const uint64_t base_epoch_sec = frame_base_epoch_us / 1000000ULL;
	                const uint64_t base_us_part = frame_base_epoch_us % 1000000ULL;
	                const auto dt0 = MakeUtcDateTimeBytesFromEpochSec(base_epoch_sec);
	                const auto dt1 = MakeUtcDateTimeBytesFromEpochSec(base_epoch_sec + 1ULL);
	                const bool tail_reserved1_enabled = IsTailReserved1Enabled();
	                const uint32_t tail_reserved1_u32 =
	                    tail_reserved1_enabled ? static_cast<uint32_t>(frame_base_epoch_us % 5000000ULL) : 0U;
	                const uint32_t tail_reserved1_tag = tail_reserved1_enabled ? 1U : 0U;

	                for (std::size_t k = 0; k < m_pending_packets.size(); ++k)
	                {
	                    auto& packet_buf = m_pending_packets[k];
	                    if (packet_buf.size() < sizeof(interface::ATX100_UDPPacket))
	                    {
	                        continue;
	                    }

	                    const uint64_t offset_us = (static_cast<uint64_t>(k) * frame_duration_us_u64) / k_packets_per_frame_u64;
	                    const uint64_t us_sum = base_us_part + offset_us;
	                    const uint32_t us_part = static_cast<uint32_t>(us_sum % 1000000ULL);
	                    const uint64_t carry_sec = us_sum / 1000000ULL;
	                    const auto& dt = (carry_sec == 0ULL) ? dt0 : dt1;

	                    auto* pkt = reinterpret_cast<interface::ATX100_UDPPacket*>(packet_buf.begin());
	                    std::memset(pkt->data_tail.reserved1, 0, sizeof(pkt->data_tail.reserved1));
	                    if (tail_reserved1_enabled)
	                    {
	                        std::memcpy(&pkt->data_tail.reserved1[0], &tail_reserved1_u32, sizeof(tail_reserved1_u32));
	                        std::memcpy(&pkt->data_tail.reserved1[6], &tail_reserved1_tag, sizeof(tail_reserved1_tag));
	                    }
	                    pkt->data_tail.timestamp = us_part;
	                    std::memcpy(pkt->data_tail.date_time, dt.data(), dt.size());
	                }
	            }

#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
                // 可选：填充 E2E CRC（默认保持 0，以免影响既有链路；需要时显式开启）
                const E2ECrcMode e2e_crc_mode = GetE2ECrcMode();
                if (e2e_crc_mode != E2ECrcMode::None)
                {
                    constexpr std::uint32_t k_seq_xor_seed = 0xA5A5A5A5u;
                    for (auto& packet_buf : m_pending_packets)
                    {
                        if (packet_buf.size() < sizeof(interface::ATX100_UDPPacket))
                        {
                            continue;
                        }
                        auto* pkt = reinterpret_cast<interface::ATX100_UDPPacket*>(packet_buf.begin());
                        pkt->e2e_header.crc = 0;

                        const auto* bytes = reinterpret_cast<const std::uint8_t*>(packet_buf.begin());
                        std::uint32_t crc = 0;
                        if (e2e_crc_mode == E2ECrcMode::Ieee)
                        {
                            crc = Crc32Ieee(bytes, sizeof(interface::ATX100_UDPPacket));
                        }
                        else if (e2e_crc_mode == E2ECrcMode::AutosarP4)
                        {
                            crc = Crc32AutosarP4(bytes, sizeof(interface::ATX100_UDPPacket));
                        }
                        else if (e2e_crc_mode == E2ECrcMode::SeqXor)
                        {
                            crc = (k_seq_xor_seed ^ static_cast<std::uint32_t>(pkt->data_tail.udp_sequence)) & 0xFFFFFFFFu;
                        }

                        pkt->e2e_header.crc = interface::ToBE32(crc);
                    }
                }
#endif  // GENERIC_LIDAR_ENABLE_DEBUG_FEATURES

	            if (is_odd_frame)
	            {
	                m_parity_counter = static_cast<uint8_t>((m_parity_counter + 1U) & 0x3FU);
            }

            m_is_odd_frame = !m_is_odd_frame;

	            // 可选：按 wall-clock 均匀发包，避免 10ms tick burst（外部解码/可视化工具通常按到达时间推算角度）
	            if (IsPacingEnabled())
	            {
	                EnsurePacingThreadStarted();
	                if (m_pacing_thread.joinable())
	                {
	                    EnqueuePacedFrame(m_pending_packets, send_window_us);
	                    m_pending_packets.clear();
	                    return;
	                }
	            }
        }
	        catch (const std::exception& e)
	        {
	            SIM_SYSTEM_ERROR("Capture error: {}", e.what());
	            m_pending_packets.clear();
	            return;
	        }
	    }

    if (IsPacingEnabled() && m_pacing_thread.joinable())
    {
        // pacing 模式下由后台线程负责发送，本线程不再按 10ms tick 进行 burst 发送。
        return;
    }

    // 100ms 周期内只在发送窗口内发送数据；默认 85ms，剩余时间留给 ECU 处理
    if (m_pending_packets.empty())
    {
        return;
    }

	    const std::int64_t elapsed_start_us = std::max<std::int64_t>(0, now_us - m_frame_start_time_us);
	    if (elapsed_start_us >= send_window_us)
	    {
	        // 兜底：到达发送窗口末尾仍有残包时，不丢半帧，直接 flush 完整发送。
	        s_ctx.m_udp_packets.reserve(m_pending_packets.size());
	        while (!m_pending_packets.empty())
	        {
	            s_ctx.m_udp_packets.push_back(std::move(m_pending_packets.front()));
	            m_pending_packets.pop_front();
	        }
	        s_ctx.m_data_ready = !s_ctx.m_udp_packets.empty();
	        return;
	    }

    const std::int64_t delta_us = std::max<std::int64_t>(0, ctx.m_simulation_delta_t.count());
    const std::int64_t elapsed_end_us = std::min<std::int64_t>(send_window_us, elapsed_start_us + delta_us);

    const std::size_t already_sent = k_packets_per_frame - m_pending_packets.size();
    const std::size_t target_sent = (static_cast<std::size_t>(elapsed_end_us) * k_packets_per_frame) / static_cast<std::size_t>(send_window_us);
    if (target_sent <= already_sent)
    {
        return;
    }

    const std::size_t to_send = std::min<std::size_t>(m_pending_packets.size(), target_sent - already_sent);

    s_ctx.m_udp_packets.reserve(to_send);
    for (std::size_t i = 0; i < to_send; ++i)
    {
        auto packet_buf = std::move(m_pending_packets.front());
        m_pending_packets.pop_front();

        s_ctx.m_udp_packets.push_back(std::move(packet_buf));
    }

    s_ctx.m_data_ready = !s_ctx.m_udp_packets.empty();
}

void GenericLidarSensor::ConvertToATX100Format(
    const raytracers::lidar::CaptureResult& result,
    std::deque<DoubleEndBuffer>& out_packets,
    bool is_odd_frame,
    uint8_t parity_counter,
    std::int64_t frame_duration_us)
{
    out_packets.clear();

    constexpr std::size_t k_packets_per_frame = 600;                                        // 每帧600个UDP包
    constexpr std::size_t k_channels_per_block = interface::ATX100_CHANNEL_NUM;             // 每个Block包含100个通道
    constexpr std::size_t k_blocks_per_frame = k_packets_per_frame * 2;                     // 每帧包含1200个Block（600包*2）
    constexpr std::size_t k_points_per_cycle = k_blocks_per_frame * k_channels_per_block;   // 每周期点数120000（Cycle0: 1200Block*100通道）

    const uint8_t parity_byte = static_cast<uint8_t>(((parity_counter & 0x3FU) << 2) | (is_odd_frame ? 0x03U : 0x00U));
    const std::int16_t motor_speed = EncodeMotorSpeed(frame_duration_us, is_odd_frame);

    const AzimuthBaseMode az_mode = GetAzimuthBaseMode();
    static std::atomic<bool> s_az_mode_logged{false};
    if (az_mode != AzimuthBaseMode::Fixed && !s_az_mode_logged.exchange(true))
    {
        SIM_INFO("[GenericLiDAR] experimental azimuth mode enabled: {}", AzimuthBaseModeToString(az_mode));
    }

    // 实验模式：从 scanning pattern 反推出每个 block 的基准角（写入 UDP DataBlock.azimuth）。
    // 注意：这与实车口径不一致（实车 azimuth 是固定 30°~150° 基准角），仅用于快速验证外部可视化表现差异。
    bool use_pattern_base_azimuth = false;
    std::array<uint16_t, k_blocks_per_frame> pattern_base_azimuth_raw{};
    if (az_mode != AzimuthBaseMode::Fixed)
    {
        const auto& scanning = result.m_scanning_pattern.get();
        const auto& lidar_data = result.m_lidar_data;

        std::size_t cycle_base = 0;
        if (!lidar_data.empty())
        {
            std::uint32_t pid_min = std::numeric_limits<std::uint32_t>::max();
            for (const auto& pt : lidar_data)
            {
                pid_min = std::min(pid_min, static_cast<std::uint32_t>(pt.m_pattern_id));
            }
            const std::size_t pid_min_sz = (pid_min == std::numeric_limits<std::uint32_t>::max()) ? 0U : static_cast<std::size_t>(pid_min);
            cycle_base = (k_points_per_cycle > 0) ? ((pid_min_sz / k_points_per_cycle) * k_points_per_cycle) : 0U;
        }

        if (cycle_base + k_points_per_cycle > scanning.size())
        {
            cycle_base = 0;
        }

        bool ok = (scanning.size() >= cycle_base + k_points_per_cycle);
        if (ok)
        {
            for (std::size_t block_index = 0; block_index < k_blocks_per_frame; ++block_index)
            {
                // odd 帧需要反转 step，因为 odd 帧的 UDP 方位角是从 150° 递减到 30°
                // 这样 block_index=0 对应 step=1199（方位角 ~150°），block_index=1199 对应 step=0（方位角 ~30°）
                const std::size_t step = is_odd_frame ? (k_blocks_per_frame - 1 - block_index) : block_index;
                const std::size_t base = cycle_base + step * k_channels_per_block;
                if (base + k_channels_per_block > scanning.size())
                {
                    ok = false;
                    break;
                }

                float base_rel_deg = 0.0f;
                if (az_mode == AzimuthBaseMode::PatternCh0)
                {
                    base_rel_deg = scanning[base].m_azimuth;
                }
                else
                {
                    std::array<float, k_channels_per_block> values{};
                    for (std::size_t ch = 0; ch < k_channels_per_block; ++ch)
                    {
                        values[ch] = scanning[base + ch].m_azimuth;
                    }
                    auto mid = values.begin() + (k_channels_per_block / 2);
                    std::nth_element(values.begin(), mid, values.end());
                    base_rel_deg = *mid;
                }

                const float base_abs_deg = base_rel_deg + 90.0f;
                const int raw = static_cast<int>(std::lround(base_abs_deg * 256.0f));
                pattern_base_azimuth_raw[block_index] = static_cast<uint16_t>(std::clamp(raw, 0, 65535));
            }
        }

        use_pattern_base_azimuth = ok;
        if (!ok)
        {
            SIM_INFO("[GenericLiDAR] pattern azimuth mode fallback to fixed (scanning_pattern_size={}, cycle_base={})", scanning.size(), cycle_base);
        }
    }

	    // 方位角基准值（Azimuth 1/2）：按 ATX100 量化口径生成偶/奇帧扫描序列，并量化到 1/256°。
	    // - Even 帧：方位角递增（ParityFlag=0）
	    // - Odd  帧：方位角递减（ParityFlag=1）
	    //
	    // 注意：为贴近实车/抓包口径，Odd/Even 的 raw 值集合默认不相交（Odd 序列插入到 Even 相邻步进的“空隙”中），
	    // 避免某些可视化工具在合帧/显示时把同一基准角映射到两套通道水平偏转（h_even/h_odd）导致“拖影/双弧线”。
	    auto encodeAzimuth256 = [&](std::size_t block_index) -> uint16_t {
	        if (use_pattern_base_azimuth)
	        {
	            return pattern_base_azimuth_raw[block_index];
	        }

	        constexpr uint32_t k_start = 30U * 256U;      // 30° in 1/256° units = 7680
	        constexpr uint32_t k_scale_num = 128U;
	        constexpr uint32_t k_scale_den = 5U;          // 0.1deg -> 25.6 -> 25/26 交替（整数截断）
	        constexpr uint32_t k_blocks = 1200U;

	        const auto even_raw = [&](uint32_t idx) -> uint32_t {
	            return k_start + ((k_scale_num * idx + 4U) / k_scale_den);
	        };

	        if (!is_odd_frame)
	        {
	            // Even 帧：30.0° → 149.8° 递增
	            // block_index=0 → 30.0°, block_index=1199 → 149.8°
	            const uint32_t raw = even_raw(static_cast<uint32_t>(block_index));
	            return static_cast<uint16_t>(raw & 0xFFFFU);
	        }

	        // Odd 帧：与 Even 不相交的递减序列（实车口径）
	        const uint32_t bi = static_cast<uint32_t>(block_index);
	        const uint32_t r = (k_blocks - 1U) - bi; // r=1199..0（对应 odd_inc 的索引）

	        uint32_t raw = 0;
	        if (r == (k_blocks - 1U))
	        {
	            raw = even_raw(r) + 24U;
	        }
	        else
	        {
	            raw = even_raw(r + 1U) - 1U;
	        }
	        return static_cast<uint16_t>(raw & 0xFFFFU);
	    };

    // 辅助lambda: 距离饱和处理 (meter -> 5mm单位, clamp到uint16_t范围)
    auto clampDistance = [](float dist_m) -> uint16_t {
        if (dist_m <= 0.0f) return 0;
        float dist_unit = dist_m * 1000.0f / interface::ATX100_DIS_UNIT;
        if (dist_unit > 65535.0f) return 65535;
        return static_cast<uint16_t>(dist_unit);
    };

    // 辅助lambda: 反射率饱和处理（按强度*100映射到[0..255]，并做四舍五入）
    auto clampReflectivity = [](float intensity) -> uint8_t {
        // aiSim: [0..1] Lambertian, >1 retroreflective（见 lidar_messages.h 的注释）。
        // 客户协议字段含义为 "reflectivity * 1%"，因此按 100 倍缩放到 [0..255]（>100 视为 retro）。
        //
        // 注意：若直接使用 static_cast<uint8_t>(scaled) 向下截断，会让大量弱回波被量化为 0。
        // 某些可视化工具会按强度做显示/过滤，容易表现为“点云缺失/稀疏”。
        // 这里采用四舍五入，并保证 intensity>0 时最小输出为 1，以贴近实车包的分布并利于可视化验证。
        if (intensity <= 0.0f)
        {
            return 0;
        }
        float scaled = intensity * 100.0f;
        scaled = std::clamp(scaled, 0.0f, 255.0f);
        int rounded = static_cast<int>(scaled + 0.5f);
        if (rounded == 0)
        {
            rounded = 1;
        }
        return static_cast<uint8_t>(rounded);
    };

	    const auto& lidar_data = result.m_lidar_data;
	    const auto& scanning = result.m_scanning_pattern.get();

	    // aiSim 可能会按 TimeOffset/角度对 scanning_pattern 重排；此时 m_pattern_id 仅用于索引 scanning，
	    // 但 pid/100、pid%100 不一定对应真实 (step,channel)。LaserId（scanning[pid].m_id）才是稳定的分桶键。
    //
    // 同时兼容两类 pattern 文件：
    // - cycle1 LaserId 采用全局编号（>=120000）：可直接用 LaserId 推导 cycle/step/channel（推荐）。
    // - cycle1 LaserId 仍为 [0..119999]：cycle 需回退到 pid/120000 判定（仅用于旧格式）。
    std::uint32_t scanning_max_laser_id = 0;
	    for (const auto& laser : scanning)
	    {
	        scanning_max_laser_id = std::max(scanning_max_laser_id, static_cast<std::uint32_t>(laser.m_id));
	    }
	    const bool laser_id_encodes_cycle = (k_points_per_cycle > 0) &&
	                                        (static_cast<std::size_t>(scanning_max_laser_id) >= k_points_per_cycle);

	    // 映射规则（与 pattern 约定保持一致）：
	    // - cycle0 的 step->azimuth 递增，对应 Even 帧（ParityFlag=0）
	    // - cycle1 的 step->azimuth 递减，对应 Odd  帧（ParityFlag=1）
	    // 因此这里不再做 step 反转，直接按 LaserId 推导的 (step,channel) 写入对应 block。

    // Debug: 导出 aiSim 原始点（及映射信息）到 CSV，便于离线核对（CloudCompare/自写脚本/Excel）。
    // 默认只导出 1 帧，避免磁盘/性能压力。
    std::ofstream dump_csv;
    std::uint64_t dump_points_written = 0;
    std::uint64_t dump_points_limit = 0;
    bool dump_enabled = false;
    std::string dump_path;
    if (IsDebugDumpEnabled())
    {
        static std::atomic<std::uint64_t> s_dump_seq{0};
        const std::uint64_t seq = s_dump_seq.fetch_add(1);
        if (seq < DebugDumpMaxFrames())
        {
            dump_points_limit = DebugDumpMaxPoints();
            dump_path = std::string(DebugDumpDir()) + "/generic_lidar_dump_" + std::to_string(seq) +
                        (is_odd_frame ? "_odd" : "_even") + "_pc" + std::to_string(static_cast<unsigned>(parity_counter)) + ".csv";
            dump_csv.open(dump_path, std::ios::out | std::ios::trunc);
            if (dump_csv.is_open())
            {
                dump_enabled = true;
                dump_csv << "idx,pattern_id,pattern_id_in_cycle,block_in,channel,block_out,pkt_idx,is_block2,"
                            "az_base_raw,az_base_abs_deg,az_base_rel_deg,"
                            "scan_laser_id,scan_time_offset_s,scan_az_deg,scan_el_deg,"
                            "point_distance_m,point_intensity,point_object_id,"
                            "used_distance_m,encoded_distance_u,encoded_reflectivity,slot_written\n";
                SIM_INFO("[GenericLiDAR][Debug] dump csv enabled: {}", dump_path);
            }
            else
            {
                SIM_INFO("[GenericLiDAR][Debug] dump csv open failed: {}", dump_path);
            }
        }
    }

    const bool debug_fixed_distance = IsDebugFixedDistanceEnabled();
    const float debug_fixed_distance_m = DebugFixedDistanceMeters();
    const bool debug_channel_distance = (!debug_fixed_distance) && IsDebugChannelDistanceEnabled();
    const float debug_channel_distance_base_m = DebugChannelDistanceBaseMeters();
    const float debug_channel_distance_step_m = DebugChannelDistanceStepMeters();

    // 步骤1：预分配600个UDP包并填充协议字段
    for (std::size_t pkt_idx = 0; pkt_idx < k_packets_per_frame; ++pkt_idx)
    {
        interface::ATX100_UDPPacket packet{};

        // 设置E2E头
        packet.setE2ELength();
        packet.setE2EDataID();

        // 设置数据尾（timestamp 在发送阶段注入）
        packet.data_tail.parity_flag = parity_byte;
        packet.data_tail.motor_speed = motor_speed;
        packet.data_tail.timestamp = 0;
        const uint32_t udp_sequence = m_udp_sequence++;
        packet.data_tail.udp_sequence = udp_sequence;

        // 实车口径：E2E counter = (udp_sequence + 1) & 0xFFFF（大端写入）
        packet.setE2ECounter(static_cast<uint16_t>((udp_sequence + 1U) & 0xFFFFU));

        // 填充方位角（每个包2个block）
        const std::size_t block1_index = pkt_idx * 2;
        const std::size_t block2_index = pkt_idx * 2 + 1;
        packet.data_body.block1.azimuth = encodeAzimuth256(block1_index);
        packet.data_body.block2.azimuth = encodeAzimuth256(block2_index);

        DoubleEndBuffer buf(sizeof(packet), 0);
        buf.insert_back(&packet, sizeof(packet));
        out_packets.push_back(std::move(buf));
    }

	    // 点云映射（关键）：
	    // - aiSim 不保证 m_lidar_data 的数组顺序与扫描顺序一致（也可能因内部剔除/多回波导致 1:N/稀疏）。
	    // - m_pattern_id 可用于索引 scanning_pattern，但 aiSim 可能按 TimeOffset/角度对 pattern 做重排；
	    //   因此这里以 LaserId（scanning[pid].m_id）作为稳定的 (step,channel) 分桶键（step-major / channel-minor）。
	    //
		    // parity=odd 时协议端方位角递减（反向扫描）。
		    // 本工具链要求 pattern 显式编码 cycle0 递增 / cycle1 递减，从而保证“raytracer 射线方向”和
		    // “UDP 基准角语义”自洽；映射阶段不再引入额外反转。
	    for (const auto& point : lidar_data)
	    {
        // aiSim 返回的 pattern_id 是 scanning_pattern 的索引（跨 cycle, ATX_Flash_Lidar包含了两个cycle共240000点，但写在了一起）。
        const std::size_t pid = static_cast<std::size_t>(point.m_pattern_id);
        if (pid >= scanning.size())
        {
            continue;
        }

        // [2026-01-27 修复] 奇偶帧 cycle 过滤：
        // 当 scanning pattern 包含两个 cycle（even/odd，各 120000 点）时，raytracer 一次 Capture
        // 会返回两个 cycle 的所有点（共 240000 点）。之前代码用 pid % k_points_per_cycle 把两个
        // cycle 映射到同一个 [0..119999] slot 范围，导致 odd cycle 的数据被覆盖/丢弃。
        //
        // 正确做法：
        // - 偶帧（is_odd_frame=false）：只使用 pattern_id [0, 120000) 即 cycle 0（h_even 偏移）
        // - 奇帧（is_odd_frame=true）：只使用 pattern_id [120000, 240000) 即 cycle 1（h_odd 偏移）
        //
        // 注意：为适配 aiSim 内部排序，这里优先用 LaserId 判定 cycle；仅当 pattern 文件不含全局 LaserId 时才回退到 pid 判定。
        const std::size_t laser_id = static_cast<std::size_t>(scanning[pid].m_id);
        const std::size_t cycle_index = (k_points_per_cycle > 0)
                                            ? (laser_id_encodes_cycle ? (laser_id / k_points_per_cycle)
                                                                      : (pid / k_points_per_cycle))
                                            : 0U;
        const bool is_odd_cycle = (cycle_index & 1U) != 0U;
        if (is_odd_cycle != is_odd_frame)
        {
            continue;  // 跳过不属于当前帧的 cycle 数据
        }
	        const std::size_t pid_in_cycle = (k_points_per_cycle > 0) ? (laser_id % k_points_per_cycle) : 0;

	        const std::size_t block_in = pid_in_cycle / k_channels_per_block;      // 0..1199
	        const std::size_t channel = pid_in_cycle % k_channels_per_block;       // 0..99
		        // pattern 已保证 cycle0 递增 / cycle1 递减；直接按 step 写入对应 block。
		        const std::size_t block_index = block_in;
	        const std::size_t pkt_idx = block_index / 2;
	        const bool is_block2 = (block_index & 1U) != 0U;

        if (pkt_idx >= out_packets.size())
        {
            continue;
        }

        auto& packet_buf = out_packets[pkt_idx];
        if (packet_buf.size() < sizeof(interface::ATX100_UDPPacket))
        {
            continue;
        }

        auto* pkt = reinterpret_cast<interface::ATX100_UDPPacket*>(packet_buf.begin());
        auto& slot = is_block2 ? pkt->data_body.block2.channels[channel] : pkt->data_body.block1.channels[channel];

        // KISS：优先写入非零距离；若已有数据则保留首次写入结果（默认 strongest return 模式下通常不会重复）
        float used_distance_m = point.m_distance;
        uint8_t used_reflectivity = 0;
        if (debug_fixed_distance)
        {
            used_distance_m = debug_fixed_distance_m;
            used_reflectivity = 100;
        }
        else if (debug_channel_distance)
        {
            used_distance_m = debug_channel_distance_base_m + static_cast<float>(channel) * debug_channel_distance_step_m;
            used_reflectivity = ClampToU8(static_cast<int>(50 + static_cast<int>(channel)));
        }
        const uint16_t dist = clampDistance(used_distance_m);

        const bool slot_can_write = (slot.distance == 0 && dist != 0);
        if (slot_can_write)
        {
            slot.distance = dist;
            slot.reflectivity = (debug_fixed_distance || debug_channel_distance) ? used_reflectivity : clampReflectivity(point.m_intensity);
        }

        if (dump_enabled && (dump_points_limit == 0 || dump_points_written < dump_points_limit))
        {
            const uint16_t az_base_raw = encodeAzimuth256(block_index);
            const double az_base_abs_deg = static_cast<double>(az_base_raw) / 256.0;
            const double az_base_rel_deg = az_base_abs_deg - 90.0;

            std::uint32_t scan_laser_id = std::numeric_limits<std::uint32_t>::max();
            double scan_time_offset_s = std::numeric_limits<double>::quiet_NaN();
            double scan_az_deg = std::numeric_limits<double>::quiet_NaN();
            double scan_el_deg = std::numeric_limits<double>::quiet_NaN();
            if (pid < scanning.size())
            {
                const auto& laser = scanning[pid];
                scan_laser_id = static_cast<std::uint32_t>(laser.m_id);
                scan_time_offset_s = static_cast<double>(laser.m_time_offset);
                scan_az_deg = static_cast<double>(laser.m_azimuth);
                scan_el_deg = static_cast<double>(laser.m_elevation);
            }

            dump_csv << dump_points_written << "," << pid << "," << pid_in_cycle << "," << block_in << "," << channel << ","
                     << block_index << "," << pkt_idx << "," << (is_block2 ? 1 : 0) << "," << az_base_raw << ","
                     << az_base_abs_deg << "," << az_base_rel_deg << "," << scan_laser_id << "," << scan_time_offset_s
                     << "," << scan_az_deg << "," << scan_el_deg << "," << static_cast<double>(point.m_distance) << ","
                     << static_cast<double>(point.m_intensity) << "," << static_cast<std::uint32_t>(point.m_object_id)
                     << "," << static_cast<double>(used_distance_m) << "," << dist << "," << static_cast<unsigned>(slot.reflectivity)
                     << "," << (slot_can_write ? 1 : 0) << "\n";
            ++dump_points_written;
        }
    }
}

void GenericLidarSensor::SendMsg(SensorContext& context)
{
    if (!context.m_data_ready || !m_send_socket || context.m_udp_packets.empty())
    {
        return;
    }

    for (auto& packet : context.m_udp_packets)
    {
        m_send_socket->AsyncSendPacketTo(std::move(packet), m_send_endpoint);
    }
}

void GenericLidarSensor::EnsurePacingThreadStarted()
{
    if (!IsPacingEnabled())
    {
        return;
    }
    if (m_pacing_thread.joinable())
    {
        return;
    }

    {
        std::lock_guard<std::mutex> lk(m_pacing_mutex);
        m_pacing_stop = false;
        m_pacing_queue.clear();
        m_pacing_generation = 0;
    }

    try
    {
        m_pacing_thread = std::thread([this]() { PacingThreadMain(); });
#if GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
        SIM_INFO("Generic LiDAR sensor '{}' UDP pacing enabled (env GENERIC_LIDAR_PACING=1)", m_name);
#else
        SIM_INFO("Generic LiDAR sensor '{}' UDP pacing enabled (delivery)", m_name);
#endif
    }
    catch (const std::exception& e)
    {
        SIM_SYSTEM_ERROR("Failed to start pacing thread: {}", e.what());
#if !GENERIC_LIDAR_ENABLE_DEBUG_FEATURES
        if (m_sensor_api)
        {
            m_sensor_api->StopSimulation("Generic LiDAR pacing thread required but failed to start");
        }
#endif
    }
}

void GenericLidarSensor::StopPacingThread()
{
    if (!m_pacing_thread.joinable())
    {
        return;
    }

    {
        std::lock_guard<std::mutex> lk(m_pacing_mutex);
        m_pacing_stop = true;
        m_pacing_queue.clear();
        ++m_pacing_generation;
    }
    m_pacing_cv.notify_all();

    try
    {
        m_pacing_thread.join();
    }
    catch (...)
    {
    }
}

void GenericLidarSensor::EnqueuePacedFrame(std::deque<DoubleEndBuffer>& packets, std::int64_t send_window_us)
{
    if (packets.empty())
    {
        return;
    }
    if (!m_send_socket)
    {
        return;
    }

    {
        std::lock_guard<std::mutex> lk(m_pacing_mutex);
        if (!m_pacing_queue.empty())
        {
            SIM_WARNING(
                "Generic LiDAR sensor '{}' pacing queue not empty ({} pkts), skip enqueue to avoid dropping partial frame",
                m_name,
                m_pacing_queue.size());
            return;
        }
    }

    const auto frame_wall_start = std::chrono::steady_clock::now();
    const std::uint64_t send_window_us_u64 = static_cast<std::uint64_t>(std::max<std::int64_t>(1, send_window_us));
    constexpr std::uint64_t k_packets_per_frame_u64 = 600ULL;

    std::deque<PacedPacket> staged;
    staged.resize(packets.size());
    for (std::size_t k = 0; k < staged.size(); ++k)
    {
        const uint64_t offset_us = (static_cast<uint64_t>(k) * send_window_us_u64) / k_packets_per_frame_u64;
        staged[k].payload = std::move(packets.front());
        packets.pop_front();
        staged[k].send_at = frame_wall_start + std::chrono::microseconds(static_cast<std::int64_t>(offset_us));
    }

    {
        std::lock_guard<std::mutex> lk(m_pacing_mutex);
        ++m_pacing_generation;
        const std::uint64_t gen = m_pacing_generation;
        for (auto& item : staged)
        {
            item.generation = gen;
        }
        m_pacing_queue = std::move(staged);
    }
    m_pacing_cv.notify_all();
}

void GenericLidarSensor::PacingThreadMain()
{
    std::unique_lock<std::mutex> lk(m_pacing_mutex);
    while (!m_pacing_stop)
    {
        if (m_pacing_queue.empty())
        {
            m_pacing_cv.wait(lk, [this]() { return m_pacing_stop || !m_pacing_queue.empty(); });
            continue;
        }

        const std::uint64_t front_gen = m_pacing_queue.front().generation;
        const auto send_at = m_pacing_queue.front().send_at;
        const bool changed = m_pacing_cv.wait_until(
            lk,
            send_at,
            [this, front_gen]() {
                return m_pacing_stop || m_pacing_queue.empty() || m_pacing_queue.front().generation != front_gen;
            });
        if (m_pacing_stop)
        {
            break;
        }
        if (changed)
        {
            continue;
        }

        if (m_pacing_queue.empty() || m_pacing_queue.front().generation != front_gen)
        {
            continue;
        }

        auto item = std::move(m_pacing_queue.front());
        m_pacing_queue.pop_front();

        auto send_socket = m_send_socket;
        const auto send_endpoint = m_send_endpoint;
        lk.unlock();
        if (send_socket)
        {
            send_socket->AsyncSendPacketTo(std::move(item.payload), send_endpoint);
        }
        lk.lock();
    }
}

} // namespace generic::sensors::lidar
