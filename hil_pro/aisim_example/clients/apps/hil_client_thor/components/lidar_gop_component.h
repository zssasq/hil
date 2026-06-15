#pragma once

#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

// #include <aimotive/simulator/sensors/vehicle/interface/vehicle_messages.h>
#include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_messages.h>
#include <aimotive/simulator/sensors/camera/interface/camera_sensor_messages.h>
#include <aimotive/simulator/resources/camera/interface/bounding_box_message.h>
#include <aimotive/simulator/resources/camera/interface/camera_output.h>
#include <aimotive/simulator/sensors/camera/interface/camera_sensor_proxy.h>
#include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h>

#include "common/base_publisher.h"
#include "common/runtime_context.h"
#include "components/timer_component.h"

#include <ad_msg_idl/perception/perception.capnp.h>


namespace hil {
namespace components {

namespace assogti = aim::sim::sensors::osi_ground_truth::interface;
namespace assci = aim::sim::sensors::camera::interface;
namespace asrci = aim::sim::resources::camera::interface;


struct FrameData {
    std::shared_ptr<assci::BoundingBoxCameraMessage> bbox_msg;
    std::shared_ptr<assci::ColorImageMessage> meta_msg;
};

struct LidarGopConfig : public TimerComponentConfig {};

class LidarGopComponent : public TimerComponent {

    // 接收
    using OsiGTMessage = assogti::SensorCapture; // OSI GT捕获的消息
    
    using BboxMessage = assci::BoundingBoxCameraMessage; //camera传感器的BoundingBox消息
    using LaneMessage = assci::LaneSeparatorCameraMessage; //camera传感器的Lane消息
    using MetaMessage = assci::ColorImageMessage; //camera传感器的color数据消息，获取长宽

    // 发布、
    using ObjectMsg = senseAD::msg::perception::ObjectFrame;

 public:
    LidarGopComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const LidarGopConfig&                                      config)
        : TimerComponent(rt, config) {}

 protected:
    bool OnInit() override;

    bool OnTick(uint64_t nano_ts) override;

 private:
    // BoundingBoxCameraMessage 的回调函数。 将收到的消息存入待处理的 map 中
    void OnBboxMessage(std::shared_ptr<BboxMessage> msg);
    // MetaMessage 的回调函数。 将收到的消息存入待处理的 map 中
    void OnMetaMessage(std::shared_ptr<MetaMessage> msg);

    void PrintFrmaeData() const;

    // 数据存储容器，用于同步不同来源的消息， Key 是消息的序列号 (sequence_number)
    std::map<uint64_t, FrameData> received_data_;

   //  std::shared_ptr<OsiGTMessage> osi_gt_data_ptr_; // OSI Ground Truth数据指针
   //  std::shared_ptr<BboxMessage> bbox_data_ptr_; // OSI Ground Truth数据指针
   //  std::shared_ptr<assfi::FusionMessage>    lidar_gop_data_ptr_;

    uint64_t count_{0};

    std::shared_ptr<hil::common::Publisher<ObjectMsg>>  lidar_gop_pub_;
};

}  // namespace components

}  // namespace hil