#pragma once

#include <aimotive/simulator/utils/schemas/schemas.h>
#include <aimotive/simulator/network/interface/message_templates.h>
#include <aimotive/simulator/sensors/common/interface/common_messages.h>
#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_messages.h>
#include <aimotive/simulator/resources/lidar/config/interface/lidar_messages.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/builtin_type_serializers.h>
#include <aimotive/simulator/network/interface/tcp_udp_endpoint.h>
#include <aimotive/simulator/utils/enum_helper/interface/aim_sim_smart_enum.h>

#include <generic/sensors/lidar/interface/atx100_udp_messages.h>

#include <cstdint>
#include <string>
#include <optional>
#include <vector>
#include <variant>

namespace generic::sensors::lidar::interface {

inline constexpr const char* g_library_name = "generic_sensors_lidar";

// ============================================================================
// 消息类型定义
// ============================================================================

enum class MessageType : std::uint32_t
{
    INIT,
    SUBSCRIBE,
    GET_CONFIG,
    LIDAR_DATA
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT, MessageType::SUBSCRIBE, MessageType::GET_CONFIG, MessageType::LIDAR_DATA)

// ============================================================================
// 配置结构
// ============================================================================

struct Config
{
    std::vector<aim::sim::time::Duration> update_intervals;
    aim::sim::time::Duration offset{0};
    aim::sim::sensors::common::interface::Mounting mounting;
    std::variant<aim::sim::resources::lidar::config::interface::LidarConfig,
                 aim::sim::resources::lidar::config::interface::FlashLidarConfig> lidar_config;

    // UDP配置
    std::string udp_send_to{"127.0.0.1:10005"};
    std::string udp_timestamp_listen{"0.0.0.0:50005"};

    // TCP 控制面：端口固定为 51007。
    // 若设置该字段，会在插件启动时覆盖环境变量 TCP_THREAD_SERVER_IP 以控制 bind 行为：
    // - 字段缺失：不覆盖（TCP 模块将使用环境变量或内部默认 0.0.0.0）
    // - 字段存在但为空字符串：不覆盖（等同于缺失）
    // - 字段存在且非空：覆盖 bind IP
    std::optional<std::string> tcp_thread_server_ip;
};

CREATE_SCHEMA(
    Config,
    "/generic/sensors/lidar/interface/Config",
    "Generic LiDAR sensor configuration",
    (update_intervals, "[us] Capture intervals", aim::sim::schemas::required()),
    (offset, "[us] Time offset"),
    (mounting, "Mounting", aim::sim::schemas::required()),
    (lidar_config, "LiDAR configuration", aim::sim::schemas::required()),
    (udp_send_to, "UDP endpoint to send LiDAR data (ip:port)"),
    (udp_timestamp_listen, "UDP endpoint to receive timestamp (ip:port)"),
    (tcp_thread_server_ip, "TCP control-plane server bind IP (ip only, port is fixed to 51007)"))

AIM_SIM_GENERATE_SERIALIZER(Config, update_intervals, offset, mounting, lidar_config, udp_send_to, udp_timestamp_listen, tcp_thread_server_ip)

// ============================================================================
// 请求/响应消息
// ============================================================================

struct InitResponse
{
    DEFINE_RESPONSE(MessageType::INIT)
    std::string m_error_message;
};

struct InitRequest
{
    DEFINE_REQUEST(InitResponse)
    std::optional<Config> m_config;
};

AIM_SIM_GENERATE_SERIALIZER(InitRequest, m_config)
AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)

struct SubscribeRequest
{
    DEFINE_SUBSCRIBE(MessageType::SUBSCRIBE)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(SubscribeRequest)

struct GetConfigResponse
{
    DEFINE_RESPONSE(MessageType::GET_CONFIG)
    Config m_config;
};

struct GetConfigRequest
{
    DEFINE_REQUEST(GetConfigResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(GetConfigRequest)
AIM_SIM_GENERATE_SERIALIZER(GetConfigResponse, m_config)

struct SensorCaptureData
{
    DEFINE_SUBSCRIBE(MessageType::LIDAR_DATA)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(SensorCaptureData)

} // namespace generic::sensors::lidar::interface
