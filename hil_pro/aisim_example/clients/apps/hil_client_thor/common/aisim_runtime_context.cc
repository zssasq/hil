#include "common/aisim_runtime_context.h"

#include <aimotive/simulator/sensors/camera/interface/camera_sensor_proxy.h>
#include <aimotive/simulator/sensors/clock/interface/clock_sensor_proxy.h>
#include <aimotive/simulator/sensors/fusion/interface/fusion_sensor_proxy.h>
#include <aimotive/simulator/sensors/fusion_lane/interface/fusion_lane_sensor_proxy.h>
#include <aimotive/simulator/sensors/gps/interface/gps_sensor_proxy.h>
#include <aimotive/simulator/sensors/imu/interface/imu_sensor_proxy.h>
#include <aimotive/simulator/sensors/isp/interface/isp_sensor_proxy.h>
#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_proxy.h>
#include <aimotive/simulator/sensors/occupancy_grid/interface/occupancy_grid_sensor_proxy.h>
#include <aimotive/simulator/sensors/parking_slot/interface/parking_slot_sensor_proxy.h>
#include <aimotive/simulator/sensors/radar/interface/radar_sensor_proxy.h>
#include <aimotive/simulator/sensors/scenario_state/interface/scenario_state_sensor_proxy.h>
#include <aimotive/simulator/sensors/ultrasonic/interface/ultrasonic_sensor_proxy.h>
#include <aimotive/simulator/sensors/vehicle/interface/vehicle_sensor_proxy.h>
#include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h>

#include <type_traits>

namespace {

template <typename Type, typename = void>
constexpr bool valid_proxy_type = false;

template <typename Type>
constexpr bool valid_proxy_type<Type,
    std::enable_if_t<
        std::is_same_v<std::decay_t<decltype(Type::LIBRARY)>, const char*> &&
        std::is_const_v<decltype(Type::LIBRARY)>>> = true;

template <typename Type>
constexpr auto CheckProxyType() -> void {
    static_assert(valid_proxy_type<Type>, "Not a valid SensorProxy");
}

// 判断是否为std::variant类型
template <typename Type>
constexpr bool is_variant_type = false;

template <typename... Types>
constexpr bool is_variant_type<std::variant<Types...>> = true;

}  // namespace

namespace hil {
namespace common {

AiSimRuntimeContext::AiSimRuntimeContext(
    const std::unique_ptr<asei::EgoVehicleProxy>& ego)
    : m_ego(ego) {
    InitProxyCreators();
}

template <class ProxyType>
void AiSimRuntimeContext::RegisterProxyCreator() {
    CheckProxyType<ProxyType>();
    auto lib_name = ProxyType::LIBRARY;
    proxy_factories_.insert_or_assign(lib_name, [&]() {
        return
            [](asei::EgoVehicleProxy&          ego,
                const asei::SensorDescription& sensor,
                const std::unordered_multimap<std::string, SubscriberBase::Ptr>&
                    subscribers) -> std::unique_ptr<ProxyType> {
                const std::string topic =
                    "/" + sensor.m_library_name + "/" + sensor.m_name;
                LOG(INFO) << " Proxy Type: " << typeid(ProxyType).name()
                          << ", topic: " << topic;

                auto vistor = [=, &subscribers](auto&& msg) {
                    auto topic_subs = subscribers.equal_range(topic);
                    auto data = std::make_shared<std::decay_t<decltype(msg)>>(
                        std::move(msg));
                    for (auto iter = topic_subs.first;
                         iter != topic_subs.second; ++iter) {
                        iter->second->TriggerUserCallback(
                            std::static_pointer_cast<void>(data));
                    }
                };

                return std::make_unique<ProxyType>(
                    ego, sensor.m_name, [=, &subscribers](auto origin_msg) {
                        using MsgType = std::decay_t<decltype(origin_msg)>;
                        // 如果 msg 是 variant 类型, 使用 visit 处理
                        // 获取 subscriber 的消息类型
                        if constexpr (is_variant_type<MsgType>) {
                            std::visit(vistor, origin_msg);
                        } else {
                            vistor(origin_msg);
                        }
                    });
            };
    });
}

void AiSimRuntimeContext::InitProxyCreators() {
    RegisterProxyCreator<
        aim::sim::sensors::camera::interface::CameraSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::clock::interface::ClockSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::fusion::interface::FusionSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::fusion_lane::interface::FusionLaneSensorProxy>();
    RegisterProxyCreator<aim::sim::sensors::gps::interface::GpsSensorProxy>();
    RegisterProxyCreator<aim::sim::sensors::imu::interface::ImuSensorProxy>();
    RegisterProxyCreator<aim::sim::sensors::isp::interface::IspSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::lidar::interface::LidarSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::lidar::interface::LidarSensorProxy>();
    RegisterProxyCreator<aim::sim::sensors::occupancy_grid::interface::
            OccupancyGridSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::osi_ground_truth::interface::OSIGroundTruthProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::parking_slot::interface::ParkingSlotSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::radar::interface::RadarSensorProxy>();
    RegisterProxyCreator<aim::sim::sensors::scenario_state::interface::
            ScenarioStateSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::ultrasonic::interface::UltrasonicSensorProxy>();
    RegisterProxyCreator<
        aim::sim::sensors::vehicle::interface::VehicleSensorProxy>();
}

void AiSimRuntimeContext::IninSensors() {
    LOG(INFO) << "AiSimRuntime Init Sensors:";
    auto sensor_descriptions = m_ego->GetSensorInfo();
    for (const auto& sensor : sensor_descriptions) {
        auto creator_factory_iter =
            proxy_factories_.find(sensor.m_library_name);
        if (creator_factory_iter != proxy_factories_.end()) {
            auto factory = (creator_factory_iter->second)();
            sensors_.push_back(
                std::move(factory(*m_ego, sensor, subscribers_)));
        }
    }
}

}  // namespace common
}  // namespace hil
