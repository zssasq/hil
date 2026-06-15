#pragma once

#include <string>

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/network/interface/socket_manager.h>
#include <aimotive/simulator/network/interface/binary_serializer_client.h>
#include <aimotive/simulator/sensors/common/interface/sensor_proxy_base.h>

#include <example/sensors/my_camera/interface/my_camera_sensor_messages.h>

namespace example::sensors::my_camera::interface {

/// @brief 相机传感器的客户端对象
class MyCameraSensorProxy : public aim::sim::sensors::common::interface::SensorProxyBase
{
public:
    static constexpr const char* LIBRARY = g_library_name;

    /// @brief 用于创建传感器的构造函数
    /// @note 调用零拷贝函数，必须为该消息类型定义自定义的convert_from函数
    /// @param ego_vehicle 
    /// @param name 
    /// @param callback 回调 此函数在新传感器数据到达时调用
    /// @param config 
    /// @param library_name 
    MyCameraSensorProxy(
        aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego_vehicle,
        std::string name,
        std::function<void(ColorImageMessage)> callback,
        std::optional<Config> config = {},
        std::string library_name = LIBRARY)
        : SensorProxyBase{ config.has_value(), ego_vehicle, std::move(name), library_name }
    {
        auto resp = m_serializer.Request(InitRequest{ std::move(config) });
        if (!resp.m_error_message.empty())
        {
            throw aim::sim::AimSimException(resp.m_error_message);
        }
        
        m_serializer.SubscribeToNotificationZeroCopy(std::move(callback));  ///< 零拷贝订阅
        m_serializer.Subscribe(aim::sim::utils::simulation_components::interface::SubscribeRequest{});
    }
    
    Config GetConfig()
    {
        return m_serializer.Request(GetConfigRequest{}).m_config;
    }

};
}