#pragma once

#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Eigen/Dense>

#include "utm_converter.h"
#include <aimotive/simulator/sensors/vehicle/interface/vehicle_messages.h>
// #include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_messages.h>
// #include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h>
// #include <aimotive/simulator/sensors/fusion_lane/interface/fusion_lane_messages.h>
// #include <aimotive/simulator/sensors/fusion_lane/interface/fusion_lane_sensor_proxy.h>

#include "common/base_publisher.h"
#include "common/runtime_context.h"
#include "components/timer_component.h"
// #include "components/utm_converter.h"

#include <ad_msg_idl/ad_sensor/sensor.capnp.h>

#include "vehicle.hpp"
// namespace senseAD::msg::sensor {
// struct Ins;
// struct Imu;
// struct Gnss;
// struct DualAntennaHeading;
// struct InsToNavi;
// }  // namespace senseAD::msg::sensor

namespace hil {
namespace components {
namespace assvi = aim::sim::sensors::vehicle::interface;
// namespace asssogti = aim::sim::sensors::osi_ground_truth::interface;
// namespace assfli = aim::sim::sensors::fusion_lane::interface;

struct DriverConfig : public TimerComponentConfig {};

class DriverComponent : public TimerComponent {

    // 接收
    using VehicleMessage = assvi::VehicleMessage;
    // using OsiGTMessage = asssogti::SensorCapture; // OSI GT捕获的消息
    // using FusionLaneMessage = assfli::FusionLaneMessage;

public:
    DriverComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
                    const DriverConfig&                      config,
                    std::shared_ptr<VehicleControlState> state)
        : TimerComponent(rt, config),control_state_(state) {}
protected:
    bool OnInit() override;
    bool OnTick(uint64_t nano_ts) override;

private:
    std::shared_ptr<VehicleMessage> vehicle_data_ptr_;
    // std::shared_ptr<OsiGTMessage> osi_gt_data_ptr_; // OSI Ground Truth数据指针
    // std::shared_ptr<FusionLaneMessage> fusionlane_data_ptr_;

    uint64_t count_{0};

    std::shared_ptr<VehicleControlState> control_state_;

    std::vector<std::pair<double, double>> lane_points_raw;
    std::string scene_name_;
    bool use_pre_calculated_traj = false;
};
} // namespace components
} // namespace hil