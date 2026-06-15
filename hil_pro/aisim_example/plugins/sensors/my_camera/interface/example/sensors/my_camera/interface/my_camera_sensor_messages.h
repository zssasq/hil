#pragma once

#include <aimotive/simulator/utils/schemas/schemas.h>
#include <aimotive/simulator/network/interface/message_templates.h>
#include <aimotive/simulator/sensors/common/interface/common_messages.h>
#include <aimotive/simulator/resources/camera/interface/camera_messages.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/builtin_type_serializers.h>
#include <aimotive/simulator/network/interface/tcp_udp_endpoint.h>

#include <aimotive/simulator/utils/enum_helper/interface/aim_sim_smart_enum.h>
#include <cstdint>

namespace example::sensors::my_camera::interface {
#define EXAMPLE_SENSORS_MY_CAMERA_NAME EXAMPLE_TOOLCHAIN_NAME "/udp_communication_sensors_my_camera@" EXAMPLE_TOOLCHAIN_VERSION
constexpr auto g_library_name = EXAMPLE_SENSORS_MY_CAMERA_NAME;


enum class MessageType : std::uint32_t
{
    INIT,       /// 初始化
    SUBSCRIBE,  ///订阅传感器的输出
    GET_CONFIG, ///获取传感器配置
    CAMERA_DATA ///传感器输出数据
};

AIM_SIM_SMART_ENUM(MessageType, MessageType::INIT, MessageType::SUBSCRIBE, MessageType::GET_CONFIG, MessageType::CAMERA_DATA)

struct Config
{
    aim::sim::time::Duration update_interval;                                       /// [us] 指示传感器捕获频率的时间值
    std::optional<aim::sim::resources::camera::interface::Config> camera_config;    /// 摄像头配置
    aim::sim::network::TcpUdpEndpoint send_data_to{"127.0.0.1:8899"};
    uint32_t ssrc;                                                                  /// RTP消息的同步源标识符

};

CREATE_SCHEMA(
    Config,
    "/aim/sim/sensors/camera/interface/Config",
    "Sensor configuration parameters",
    (update_interval, "[us] A time value indicating how often the sensor should be captured", aim::sim::schemas::required()),
    (camera_config, "Camera configuration"))

AIM_SIM_GENERATE_SERIALIZER(Config, update_interval, camera_config)

/// @brief 初始化响应
struct InitResponse
{
    DEFINE_RESPONSE(MessageType::INIT)
    
    std::string m_error_message;    ///指示初始化失败原因的错误消息
};

struct InitRequest
{
    DEFINE_REQUEST(InitResponse)

    std::optional<Config> m_config; ///传感器初始化配置数据
};

AIM_SIM_GENERATE_SERIALIZER(InitRequest, m_config)
AIM_SIM_GENERATE_SERIALIZER(InitResponse, m_error_message)

/// @brief 订阅响应
struct SubscribeRequest
{
    DEFINE_SUBSCRIBE(MessageType::SUBSCRIBE)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(SubscribeRequest)

/// @brief 获取配置响应
struct GetConfigResponse
{
    DEFINE_RESPONSE(MessageType::GET_CONFIG)

    Config m_config;    ///传感器配置数据
};

struct GetConfigRequest
{
    DEFINE_REQUEST(GetConfigResponse)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(GetConfigRequest)
AIM_SIM_GENERATE_SERIALIZER(GetConfigResponse, m_config)

struct SensorCaptureData{
    DEFINE_SUBSCRIBE(MessageType::CAMERA_DATA)
};

AIM_SIM_GENERATE_SERIALIZER_ZERO(SensorCaptureData)


/// @brief 可订阅的相机消息类型，带有可选的彩色图像数据/分割图像数据/深度/...

struct ColorImageMessage
{
    DEFINE_SUBSCRIBE(MessageType::CAMERA_DATA)

    std::string m_vehicle_name;  /// ego 名字
    std::string m_name;          /// Sensor 名字

    aim::sim::time::Duration m_timestamp;  /// 消息的创建时间戳（从模拟开始算起的微秒
    uint64_t m_sequence_number;            /// 消息序列号
    std::optional<aim::sim::resources::camera::interface::ColorImage> m_color_image;  ///根据渲染参数渲染的相机彩色图像
};

AIM_SIM_GENERATE_SERIALIZER(ColorImageMessage, m_vehicle_name, m_name, m_timestamp, m_sequence_number, m_color_image)

/// @brief RTP 消息, width/height/encoding_type：Little Endian; flags/sequence_number/timestamp/ssrc: Big Endian
struct RTPMessage {
    uint16_t flags = 25090; // RTP version == 2, Payload type == 98
    uint16_t sequence_number = 0;   /// Sequence number用于跟踪数据包
    uint32_t timestamp = 0;         /// 时间戳
    uint32_t ssrc = 0;              /// 同步源标识符，唯一标识一个RTP流
    uint16_t width = 0;             /// 宽度
    uint16_t height = 0;            /// 高度
    uint32_t encoding_type;         /// 编码类型
    aim::sim::DoubleEndBuffer data; /// 数据载荷
};

inline size_t serialized_size(const RTPMessage& msg){
    return 20 + msg.data.size(); 
    // 20 是所有固定长度变量（flags、seq_num 等）的大小（以字节为单位）；
    // flag 2 字节，seq_num 2 字节，timestamp 4 字节，ssrc 4 字节，width 2 字节，height 2 字节，encoding_type 4 字节
}

/// @brief 序列化RTPMessage
/// @param buffer 
/// @param msg 
/// @param order 
inline void buffer_back(aim::sim::DoubleEndBuffer& buffer, const RTPMessage& msg, aim::sim::DoubleEndBuffer::ByteOrder order) {
    buffer.push_back(msg.flags, aim::sim::DoubleEndBuffer::ByteOrder::Network);
    buffer.push_back(msg.sequence_number, aim::sim::DoubleEndBuffer::ByteOrder::Network);
    buffer.push_back(msg.timestamp, aim::sim::DoubleEndBuffer::ByteOrder::Network);
    buffer.push_back(msg.ssrc, aim::sim::DoubleEndBuffer::ByteOrder::Network);
    buffer.push_back(msg.width, aim::sim::DoubleEndBuffer::ByteOrder::LittleEndian);
    buffer.push_back(msg.height, aim::sim::DoubleEndBuffer::ByteOrder::LittleEndian);
    buffer.push_back(msg.encoding_type, aim::sim::DoubleEndBuffer::ByteOrder::LittleEndian);
    buffer.insert_back(msg.data.data(), msg.data.size());
}

inline aim::sim::DoubleEndBuffer convert_to(ColorImageMessage&& msg)
{
    aim::sim::DoubleEndBuffer buffer = std::move(msg.m_color_image->m_data);
    buffer.push_front(msg.m_color_image->m_height);
    buffer.push_front(msg.m_color_image->m_width);
    buffer.push_front(msg.m_color_image->m_name);
    buffer.push_front(msg.m_color_image->m_image_type);
    buffer.push_front(msg.m_sequence_number);
    buffer.push_front(msg.m_timestamp);
    buffer.push_front(msg.m_name);
    buffer.push_front(msg.m_vehicle_name);
    return buffer;
}
inline ColorImageMessage convert_from(aim::sim::DoubleEndBuffer&& buffer, const ColorImageMessage&)
{
    ColorImageMessage msg;
    aim::sim::DoubleEndBuffer::ByteOrder order = aim::sim::DoubleEndBuffer::ByteOrder::Local;

    msg.m_vehicle_name = buffer.pop_front<std::string>(order);
    msg.m_name = buffer.pop_front<std::string>(order);
    msg.m_timestamp = buffer.pop_front<aim::sim::time::Duration>(order);
    msg.m_sequence_number = buffer.pop_front<uint64_t>(order);

    msg.m_color_image = aim::sim::resources::camera::interface::ColorImage();
    msg.m_color_image->m_image_type = buffer.pop_front<aim::sim::resources::camera::interface::ImageType>(order);
    msg.m_color_image->m_name = buffer.pop_front<std::string>(order);
    msg.m_color_image->m_width = buffer.pop_front<uint32_t>(order);
    msg.m_color_image->m_height = buffer.pop_front<uint32_t>(order);
    msg.m_color_image->m_data = std::move(buffer);

    return msg;
}

}