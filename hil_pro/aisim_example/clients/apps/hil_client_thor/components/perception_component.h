#pragma once

#include <memory>
#include <array>
#include <vector>

#include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_messages.h>
#include <aimotive/simulator/sensors/camera/interface/camera_sensor_messages.h>
#include <aimotive/simulator/resources/camera/interface/bounding_box_message.h>
#include <aimotive/simulator/resources/camera/interface/camera_output.h>
#include <aimotive/simulator/sensors/camera/interface/camera_sensor_proxy.h>
#include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h>

#include "common/base_publisher.h"
#include "common/runtime_context.h"
#include "common/laneline.h"
#include "components/timer_component.h"

#include <ad_msg_idl/perception/perception.capnp.h>
#include <ad_msg_idl/ad_gac/fusionlane.capnp.h>

#include "vehicle.hpp"

namespace senseAD::msg::sensor {
struct Perception;
}  // namespace senseAD::msg::sensor

namespace hil {
namespace components {

namespace asssogti = aim::sim::sensors::osi_ground_truth::interface;
namespace assci    = aim::sim::sensors::camera::interface;
namespace asrci    = aim::sim::resources::camera::interface;

struct FrameDataPerception {
    std::shared_ptr<assci::BoundingBoxCameraMessage> bbox_msg;
    std::shared_ptr<assci::ColorImageMessage>        meta_msg;
};

struct PerceptionConfig : public TimerComponentConfig {};

/**
 * @class PerceptionComponent
 * @brief 订阅aiSim的Camera传感器数据，转换成统一的Perception
 * Object消息格式并发布
 * @details @details
 *   1. 订阅 aimotive 的 BoundingBoxCameraMessage 和 ImageBase
 *   2. 基于消息的序列号（sequence number）同步这两种消息
 *   3. 解析目标框数据，将归一化坐标转换为像素坐标。
 *   4. 根据预定义的类别（杆、交通标志等）填充到
 *   5. 如果还需要更多，OSI提供了包含车灯在内的其他完整真值信息
 */
class PerceptionComponent : public TimerComponent {
    // 接收
    using OsiGTMessage = asssogti::SensorCapture;  // OSI GT捕获的消息

    using BBoxMessage =
        assci::BoundingBoxCameraMessage;  // camera传感器的BoundingBox消息
    using LaneMessage =
        assci::LaneSeparatorCameraMessage;  // camera传感器的Lane消息
    using MetaMessage =
        assci::ColorImageMessage;  // camera传感器的color数据消息，获取长宽

    // 发布
    using EnvODDMessage =
        senseAD::msg::perception::EnvODDFrame;  // event_odd 10hz
    using SemanticsMessage =
        senseAD::msg::perception::RoadSemanticsFrame;  // semantic 10hz
    using GeometryMessage =
        senseAD::msg::perception::RoadGeometryFrame;  // geometry 10hz
    using FusionLaneMessage =
        gac::rscl::fusionlane::FusionLane;  // fusionlane 20hz
 public:
    PerceptionComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const PerceptionConfig&                                      config,
        std::shared_ptr<VehicleControlState>                         state)
        : TimerComponent(rt, config), control_state_(state) {}

 protected:
    bool OnInit() override;
    bool OnTick(uint64_t nano_ts) override;

    uint64_t getLaneAge(uint64_t id) const {
        auto it = lane_boundary_id_age_.find(id);
        if (it != lane_boundary_id_age_.end()) {
            return it->second;
        }
        return -1;  // 表示未找到
    }  // 获取指定ID的age，如果ID不存在则返回-1（或抛出异常）

    void updateLaneAgeById(uint64_t id) {
        // .emplace() 会尝试用 (id, 0) 来构造一个新元素。
        // 它返回一个
        // std::pair。第一个成员(first)是迭代器，第二个成员(second)是bool。
        // - 如果 id 不存在：插入成功，.second 为 true，.first 指向新元素 {id,
        // 0}。
        // - 如果 id 已存在：插入失败，.second 为 false，.first 指向已存在元素
        // {id, age}。
        auto result = lane_boundary_id_age_.emplace(id, 0);

        // 如果插入操作没有发生 (result.second 为 false)，
        // 这意味着 id 之前就已经存在了，所以我们需要将其 age 加 1。
        if (!result.second) {
            // result.first 是指向已存在元素的迭代器，我们访问其 .second
            // 成员（也就是age）并自增。
            result.first->second++;
        }
    }

 private:
    /**
     * @brief BoundingBoxCameraMessage 的回调函数。
     * @details 将收到的消息存入待处理的 map 中。
     */
    void OnBBoxMessage(std::shared_ptr<BBoxMessage> msg);
    /**
     * @brief MetaMessage 的回调函数。
     * @details 将收到的消息存入待处理的 map 中。
     */
    void OnMetaMessage(std::shared_ptr<MetaMessage> msg);

    void OnTickEnvOddMsg(uint64_t nano_ts);
    void OnTickRoadSemantics120(
        uint64_t nano_ts, const FrameDataPerception& data);
    void OnTickRoadSemantics30(uint64_t nano_ts);
    void OnTickRoadGeometry(
        uint64_t nano_ts, const std::vector<hil::common::LaneLine>& lanelines);
    void OnTickFusionLane(
        uint64_t nano_ts, const std::vector<hil::common::LaneLine>& lanelines);

    /**
     * 根据静态的cone创建虚拟 road edge
     */
    std::vector<std::vector<hil::common::Point2D>> BuildVirtualRoadEdge(
        const FrameDataPerception& data);

    // 数据存储容器，用于同步不同来源的消息。
    // Key 是消息的序列号 (sequence_number)
    std::map<uint64_t, FrameDataPerception> received_data_;

    //存放lane对应的id与age
    std::unordered_map<uint64_t, uint64_t> lane_boundary_id_age_;

    std::shared_ptr<OsiGTMessage> osi_gt_data_ptr_;  // OSI Ground Truth数据指针

    std::shared_ptr<hil::common::Publisher<EnvODDMessage>>
        env_odd_pub_;  // perception/center_camera_fov120/env_odd消息发布器
    std::shared_ptr<hil::common::Publisher<SemanticsMessage>>
        fov120_rs_pub_;  // perception/center_camera_fov120/road_semantics消息发布器
    std::shared_ptr<hil::common::Publisher<SemanticsMessage>>
        fov30_rs_pub_;  // perception/center_camera_fov30/road_semantics消息发布器
    std::shared_ptr<hil::common::Publisher<GeometryMessage>>
        road_geometry_pub_;  // perception/nv_cameras/road_geometry消息发布器
    std::shared_ptr<hil::common::Publisher<FusionLaneMessage>>
        fusion_lane_pub_;  // perception/fusionlane消息发布器

    uint64_t count_{0};      // 计数器
    uint64_t pub_count_{0};  // garren250918
    int16_t sensorId_0 = 1;  // 传感器ID，/center_camera_fov120/road_semantics
    int16_t sensorId_1 = 8;  // 传感器ID，/center_camera_fov120/env_odd
    int16_t sensorId_2 = 9;  // 传感器ID，/center_camera_fov30/road_semantics
    int16_t sensorId_3 = 10;  // 传感器ID，/nv_cameras/road_geometry

    std::shared_ptr<VehicleControlState> control_state_;
};
}  // namespace components
}  // namespace hil