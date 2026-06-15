#pragma once
#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "utm_converter.h"
#include <aimotive/simulator/sensors/vehicle/interface/vehicle_messages.h>
#include <aimotive/simulator/sensors/gps/interface/gps_messages.h>
#include <aimotive/simulator/sensors/imu/interface/imu_messages.h>
#include <aimotive/simulator/sensors/vehicle/interface/vehicle_sensor_proxy.h>
#include <aimotive/simulator/sensors/imu/interface/imu_sensor_proxy.h>
#include <aimotive/simulator/sensors/gps/interface/gps_sensor_proxy.h>

#include "common/base_publisher.h"
#include "common/runtime_context.h"
#include "components/timer_component.h"
#include "components/utm_converter.h"

#include <ad_msg_idl/ad_sensor/sensor.capnp.h>

namespace senseAD::msg::sensor {
struct Ins;
struct Imu;
struct Gnss;
struct DualAntennaHeading;
struct InsToNavi;
}  // namespace senseAD::msg::sensor

namespace hil {
namespace components {
namespace assvi = aim::sim::sensors::vehicle::interface;
namespace assgi = aim::sim::sensors::gps::interface;
namespace assii = aim::sim::sensors::imu::interface;

struct LocalizationConfig : public TimerComponentConfig {};
/**
 * @class LocalizationComponent
 * @brief 订阅aiSim的Vehicle、IMU、GPS传感器数据，转换成统一的INS、IMU、GNSS、DualAntennaHeading、InsToNav消息格式并发布
 * @details
 *   1. 订阅 aimotive 的 VehicleMessage、ImuMessage 和 GpsMessage
 *   2. 将这些数据转换为 INS、IMU、GNSS、DualAntennaHeading、InsToNav 消息格式
 *   3. 发布到对应的主题上
 */
class LocalizationComponent : public TimerComponent {

    // 接收
    using GpsMessage     = assgi::GpsMessage;
    using ImuMessage     = assii::ImuMessage;
    using VehicleMessage = assvi::VehicleMessage;

    // 发布
    using InsMessage  = senseAD::msg::sensor::Ins;                 // 100hz
    using IMUMessage  = senseAD::msg::sensor::Imu;                 // 100hz
    using GnssMessage = senseAD::msg::sensor::Gnss;                // 1hz
    using RtkMessage  = senseAD::msg::sensor::DualAntennaHeading;  // 5hz
    using InsToNavMessage = senseAD::msg::sensor::InsToNavi;        // 1hz

public:
    LocalizationComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const LocalizationConfig&                                      config)
        : TimerComponent(rt, config) {}
protected:
    bool OnInit() override;
    bool OnTick(uint64_t nano_ts) override;

private:
    std::shared_ptr<VehicleMessage> vehicle_data_ptr_;
    std::shared_ptr<ImuMessage>     imu_data_ptr_;
    std::shared_ptr<GpsMessage>     gps_data_ptr_;

    uint64_t count_{0};

    std::shared_ptr<hil::common::Publisher<InsMessage>>  ins_pub_;
    std::shared_ptr<hil::common::Publisher<IMUMessage>>  imu_pub_;
    std::shared_ptr<hil::common::Publisher<GnssMessage>> gnss_pub_;
    std::shared_ptr<hil::common::Publisher<RtkMessage>>  rtk_pub_;
    std::shared_ptr<hil::common::Publisher<InsToNavMessage>> ins_to_nav_pub_;
};
} // namespace components
} // namespace hil