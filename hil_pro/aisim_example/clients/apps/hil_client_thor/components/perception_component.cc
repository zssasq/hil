#include "perception_component.h"
#include <glog/logging.h>
#include <ostream>
#include <unordered_map>

#include <set>
#include <utility>

namespace hil {
namespace components {

using namespace hil::common;
namespace {  // 匿名命名空间，存放辅助函数
int16_t convertClassNameToLabel(const std::string& class_name) {
    static const std::unordered_map<std::string, int16_t> class_label_map = {
        {"Pedestrian", 1}, {"Car", 2}, {"Truck", 6}, {"Bus", 8},
        {"Bicycle", 16}, {"Pole", 285}
        // 可以在这里继续添加更多类型
    };
    auto it = class_label_map.find(class_name);
    return it != class_label_map.end() ? it->second : 0;
}

double pointToSegmentDistanceSquared(
    const Point2D& p, const Point2D& v, const Point2D& w) {
    // Vector vw
    const double vx = w.x - v.x;
    const double vy = w.y - v.y;

    const double l2 = vx * vx + vy * vy;  // Squared length of the segment

    // If the segment has zero length, return distance from p to v
    if (l2 == 0.0) {
        const double dx = p.x - v.x;
        const double dy = p.y - v.y;
        return dx * dx + dy * dy;
    }

    // Consider the line extending the segment, parameterized as v + t * (w -
    // v). We find projection of point p onto the line. It falls where t =
    // [(p-v) . (w-v)] / |w-v|^2
    const double t = ((p.x - v.x) * vx + (p.y - v.y) * vy) / l2;

    // If the projection falls outside the segment, clamp t to the nearest
    // endpoint.
    if (t < 0.0) {
        // Closest point is v
        const double dx = p.x - v.x;
        const double dy = p.y - v.y;
        return dx * dx + dy * dy;
    }
    if (t > 1.0) {
        // Closest point is w
        const double dx = p.x - w.x;
        const double dy = p.y - w.y;
        return dx * dx + dy * dy;
    }

    // The projection falls onto the segment.
    Point2D      projection(v.x + t * vx, v.y + t * vy);
    const double dx = p.x - projection.x;
    const double dy = p.y - projection.y;
    return dx * dx + dy * dy;
}

double calculateDistanceToLane(const Point2D& point, const LaneLine& lane) {
    // A lane boundary must have at least two points to form a segment.
    if (lane.points.size() < 2) {
        return -1.0;  // Indicate an error or invalid input.
    }

    double min_dist_sq = std::numeric_limits<double>::max();

    // Iterate through all segments of the lane
    for (size_t i = 0; i < lane.points.size() - 1; ++i) {
        const auto& p1 = lane.points[i];
        const auto& p2 = lane.points[i + 1];

        double dist_sq = pointToSegmentDistanceSquared(point, p1, p2);

        if (dist_sq < min_dist_sq) {
            min_dist_sq = dist_sq;
        }
    }

    return std::sqrt(min_dist_sq);
}

uint8_t toFusionLaneLineType(uint8_t geometry_line_type) {
    static std::unordered_map<uint8_t, uint8_t> mapping{
        {3, 5}, {4, 6}, {5, 4}, {6, 3}, {8, 33}, {9, 34}, {10, 7}, {13, 0}};

    auto it = mapping.find(geometry_line_type);

    if (it != mapping.end()) {
        return it->second;
    }
    return geometry_line_type;
}

}  // namespace

bool PerceptionComponent::OnInit() {
    context_->CreateSubscriber<OsiGTMessage>("/osi_ground_truth_sensor/osi_gt",
        [=](std::shared_ptr<OsiGTMessage> msg) {
            std::atomic_store(&osi_gt_data_ptr_, msg);
            // LOG(INFO) << "OSI GT Msg, frame: " << *msg;
        });
    context_->CreateSubscriber<BBoxMessage>("/sensors_camera/enc_front_main",
        [this](std::shared_ptr<BBoxMessage> msg) {
            this->OnBBoxMessage(msg);
            // LOG(INFO) << "BBox Msg, frame: " << *msg;
        });

    context_->CreateSubscriber<MetaMessage>("/sensors_camera/enc_front_main",
        [this](std::shared_ptr<MetaMessage> msg) {
            this->OnMetaMessage(msg);
            // LOG(INFO) << "Meta Msg, frame: " << *msg;
        });

    env_odd_pub_ = context_->CreatePublisher<EnvODDMessage>(
        "/perception/center_camera_fov120/env_odd");
    fov120_rs_pub_ = context_->CreatePublisher<SemanticsMessage>(
        "/perception/center_camera_fov120/road_semantics");
    fov30_rs_pub_ = context_->CreatePublisher<SemanticsMessage>(
        "/perception/center_camera_fov30/road_semantics");
    road_geometry_pub_ = context_->CreatePublisher<GeometryMessage>(
        "/perception/nv_cameras/road_geometry");
    fusion_lane_pub_ =
        context_->CreatePublisher<FusionLaneMessage>("/perception/fusionlane");

    LOG(INFO) << "Perception component initialized successfully.";
    return true;
}

// BoundingBox 消息的回调函数
void PerceptionComponent::OnBBoxMessage(std::shared_ptr<BBoxMessage> msg) {
    // 使用消息的序列号作为 Key，将消息存入 map
    received_data_[msg->m_sequence_number].bbox_msg = msg;
}

// ImageMetadata 消息的回调函数
void PerceptionComponent::OnMetaMessage(std::shared_ptr<MetaMessage> msg) {
    // 使用消息的序列号作为 Key，将消息存入 map
    // 当同一个 sequence_number 的 bbox_msg 和 meta_msg
    // 都到达时，这一帧的数据就完整了
    received_data_[msg->m_sequence_number].meta_msg = msg;
}

bool PerceptionComponent::OnTick(uint64_t nano_ts) {
    // 遍历待处理的 map，检查是否有完整的帧数据
    uint64_t frame_to_process_seq = 0;

    for (const auto& [seq, data] : received_data_) {
        if (data.bbox_msg && data.meta_msg) {
            frame_to_process_seq = seq;
        }
    }
    // 如果没有完整的帧数据，直接返回
    if (frame_to_process_seq == 0) {
        LOG(INFO) << "No complete frame data to process.";
        return false;
    }

    // 取出完整的数据并从map中删除
    auto data = received_data_[frame_to_process_seq];
    // received_data_.erase(frame_to_process_seq);

    // ======================= 0. 获取原始的车道线边界列表

    auto osi_gt_data_ptr = std::atomic_load(&osi_gt_data_ptr_);

    const auto& all_lanes       = osi_gt_data_ptr->m_lane;
    const auto& lane_boundaries = osi_gt_data_ptr->m_lane_boundary;
    const auto& moving_objects  = osi_gt_data_ptr->m_moving_objects;
    const auto& host_vehicle_id = osi_gt_data_ptr->m_host_vehicle_id;

    // 获取自车左右轮位置 (后续用于距离计算)
    Point2D wheel_position_left(0, 0);
    Point2D wheel_position_right(0, 0);
    for (const auto& moving_object : moving_objects) {
        if (moving_object.m_id == host_vehicle_id) {
            wheel_position_left = {
                moving_object.m_vehicle_attributes.m_wheel_data[1].m_position.x,
                moving_object.m_vehicle_attributes.m_wheel_data[1]
                    .m_position.y};
            wheel_position_right = {
                moving_object.m_vehicle_attributes.m_wheel_data[0].m_position.x,
                moving_object.m_vehicle_attributes.m_wheel_data[0]
                    .m_position.y};
            break;
        }
    }

    // 虚拟路沿：获取成排的 cone，对点聚合成线形成 road edge
    auto vitrual_edges = BuildVirtualRoadEdge(data);

    // ======================= 1. 原始数据提取与初步过滤 =======================
    std::vector<LaneLine> raw_segments;
    for (const auto& lb : lane_boundaries) {
        if (lb.m_boundary_line.empty()) {
            continue;
        }

        std::vector<Point2D> filtered_points;
        for (const auto& point : lb.m_boundary_line) {
            // 保持原有的空间ROI过滤
            if (-20 < point.m_position.x && point.m_position.x < 120 &&
                -40 < point.m_position.y && point.m_position.y < 40) {
                filtered_points.push_back(
                    {point.m_position.x, point.m_position.y});
            }
        }

        if (!filtered_points.empty()) {
            filtered_points.erase(
                std::unique(filtered_points.begin(), filtered_points.end()),
                filtered_points.end());
            LaneLine laneline;
            laneline.original_id = lb.m_id;
            laneline.points      = filtered_points;
            raw_segments.push_back(laneline);
        }
    }

    for (const auto& virtual_edge : vitrual_edges) {
        LaneLine laneline;
        laneline.logical_id      = 0;
        laneline.original_id     = 0;
        laneline.points          = virtual_edge;
        laneline.props.line_type = 10;
        laneline.props.edge_type = 2;

        raw_segments.push_back(laneline);
    }

    LOG(INFO) << "Step 1: Extracted " << raw_segments.size()
              << " raw segments after ROI filtering.";

    std::vector<LaneLine> lanelines = FilterLaneLines(raw_segments);

    AssignLaneLineIds(lanelines);

    for (auto& laneline : lanelines) {
        updateLaneAgeById(laneline.logical_id);
    }

    // ======================= 6. 计算车轮-车道线距离 =======================
    // (left, right), 初始化为无效值
    std::pair<double, double> wheel_lane_distance = {-1.0, -1.0};

    // 找到逻辑ID为0和1的车道线
    const LaneLine* left_lane  = nullptr;
    const LaneLine* right_lane = nullptr;
    {
        for (const auto& lane : lanelines) {
            if (lane.logical_id == 0) left_lane = &lane;
            if (lane.logical_id == 1) right_lane = &lane;
        }
        if (left_lane) {
            wheel_lane_distance.first =
                calculateDistanceToLane(wheel_position_left, *left_lane);
        }
        if (right_lane) {
            wheel_lane_distance.second =
                calculateDistanceToLane(wheel_position_right, *right_lane);
        }
        for (auto& lane : lanelines) {
            lane.dist_to_left_bumper  = wheel_lane_distance.first;
            lane.dist_to_rigth_bumper = wheel_lane_distance.second;
        }
    }

    // ======================= 7. 计算自车车道中心线点 =======================
    LOG(INFO) << "Wheel Lane Distance: " << wheel_lane_distance.first << ", " << wheel_lane_distance.second;

    if (left_lane && right_lane) {
        control_state_->SetLaneDistance(wheel_lane_distance.first,
            wheel_lane_distance.second, left_lane->poly_coeffs,
            right_lane->poly_coeffs);
    }

    if (0 == pub_count_ % 5) {
        OnTickFusionLane(nano_ts, lanelines);
    }
    if (0 == pub_count_ % 10) {
        OnTickEnvOddMsg(nano_ts);
        OnTickRoadSemantics120(nano_ts, data);

        OnTickRoadSemantics30(nano_ts);
        OnTickRoadGeometry(nano_ts, lanelines);
    }

    pub_count_++;
    count_++;
    return true;
}

std::vector<std::vector<Point2D>> PerceptionComponent::BuildVirtualRoadEdge(
    const FrameDataPerception& data) {
    const auto& bbox_msg = data.bbox_msg;

    std::vector<Point2D> points;
    points.reserve(bbox_msg->m_bounding_box_messages.m_objects.size() +
                   bbox_msg->m_bounding_box_messages.m_obstacles.size());

    for (const auto& obj : bbox_msg->m_bounding_box_messages.m_obstacles) {
        // ROI
        if (-20 < obj.m_3d_origin.x && obj.m_3d_origin.x < 120 &&
            -40 < obj.m_3d_origin.y && obj.m_3d_origin.y < 40) {
            points.emplace_back(obj.m_3d_origin.x, obj.m_3d_origin.y);
        }
    }
    for (const auto& obj : bbox_msg->m_bounding_box_messages.m_objects) {
        // ROI
        if (-20 < obj.m_3d_origin.x && obj.m_3d_origin.x < 120 &&
            -40 < obj.m_3d_origin.y && obj.m_3d_origin.y < 40) {
            points.emplace_back(obj.m_3d_origin.x, obj.m_3d_origin.y);
        }
    }

    // 三次多项式拟合，最少需要 4 个点
    // 至少5个 cones才能组成 road edge
    LOG(INFO) << "Find Gop point: " << points.size();
    if (points.size() < 5) {
        return {};
    }

    auto vitural_road_edges = extractVirtualBoundaries(points);

    LOG(INFO) << "Virtual Road Egeds: " << vitural_road_edges.size();
    return vitural_road_edges;
}

void PerceptionComponent::OnTickEnvOddMsg(uint64_t nano_ts) {
    // 构建要发布的 center_camera_fov120/env_odd 消息
    auto env_odd_msg = env_odd_pub_->NewMessage();
    auto msg_builder = env_odd_msg->MsgBuilder();
    msg_builder.getHeader().setSeq(count_);
    msg_builder.getHeader().getTime().setNanoSec(nano_ts);
    msg_builder.setFrameTimestampNs(nano_ts);
    msg_builder.setSensorId(sensorId_0);

    msg_builder.getSceneInfo().setSceneBrightnessInfo(0);
    msg_builder.getSceneInfo().setSceneWeatherInfo(1);
    msg_builder.getSceneInfo().setSceneEnvironmentInfo(1);

    msg_builder.setCityLightsInfo(0);
    msg_builder.setBlobNum(0);

    env_odd_pub_->Pub(std::move(env_odd_msg));  // 120_odd 10Hz
}

void PerceptionComponent::OnTickRoadSemantics120(
    uint64_t nano_ts, const FrameDataPerception& data) {
    const auto& bbox_msg = data.bbox_msg;
    const auto& meta_msg = data.meta_msg;

    std::vector<asrci::BoundingBoxObject> poles;

    // 不太确定pole在哪个里面所以都找了一下
    for (const auto& obj : bbox_msg->m_bounding_box_messages.m_obstacles) {
        if (obj.m_class == "Pole") {
            poles.push_back(obj);
        }
    }
    for (const auto& obj : bbox_msg->m_bounding_box_messages.m_objects) {
        if (obj.m_class == "Pole") {
            poles.push_back(obj);
        }
    }
    LOG(INFO) << "Poles size: " << poles.size();

    // 获取图像尺寸，用于坐标转换
    const float img_width  = meta_msg->m_color_image.m_width;
    const float img_height = meta_msg->m_color_image.m_height;

    //构建要发布的 center_camera_fov120/road_semantics 消息
    auto road_semantics_msg = fov120_rs_pub_->NewMessage();
    auto msg_builder        = road_semantics_msg->MsgBuilder();
    msg_builder.getHeader().getTime().setNanoSec(nano_ts);
    msg_builder.getHeader().setSeq(count_);
    // 图像sensor的时间戳(ns),是否需要和上面的时间戳一致？
    msg_builder.setFrameTimestampNs(nano_ts);

    msg_builder.setSensorId(sensorId_1);
    msg_builder.setSensorName("center_camera_fov120");

    // 填充roadSemantics字段，包含了trafficLightResult, trafficSignResult,
    // roadMarkerResult和boardPoleResult
    auto perception_road_semantics_builder = msg_builder.getRoadSemantics();

    // 由于aiSim没有针对boardPoleResult的接口(Pole类型没有)，所以这里手动实现

    if (!poles.empty()) {
        auto poles_builder =
            perception_road_semantics_builder.initBoardPoleResults(
                poles.size());
        for (size_t i = 0; i < poles.size(); i++) {
            const auto& pole_obj     = poles[i];
            auto        pole_builder = poles_builder[i];
            pole_builder.setLabel(convertClassNameToLabel(pole_obj.m_class));
            pole_builder.setTrackId(pole_obj.m_id);
            pole_builder.setTypeConfidence(1.0f);       // 置信度设为1.0
            pole_builder.setExistenceConfidence(1.0f);  // 置信度设为1.0
            // 填充bbox2dInfo,包括rawDetectionBox和trackedInfo
            auto bbox_2dinfo_builder = pole_builder.getBbox2dInfo();

            auto raw_detection_box_builder =
                bbox_2dinfo_builder.getRawDetectionBox();
            auto tracked_box_builder = bbox_2dinfo_builder.getTrackedBox();

            raw_detection_box_builder.setInitialized(true);
            raw_detection_box_builder.setTopLeftX(
                pole_obj.m_2d_origin.x * img_width);
            raw_detection_box_builder.setTopLeftY(
                pole_obj.m_2d_origin.y * img_height);
            raw_detection_box_builder.setBottomRightX(
                (pole_obj.m_2d_origin.x + pole_obj.m_2d_extent.x) * img_width);
            raw_detection_box_builder.setBottomRightY(
                (pole_obj.m_2d_origin.y + pole_obj.m_2d_extent.y) * img_height);
            raw_detection_box_builder.setConfidence(1.0f);  // 置信度设置为1.0
            raw_detection_box_builder.setIsLeftSideTruncated(
                false);  // 不确定是什么
            raw_detection_box_builder.setIsRightSideTruncated(false);
            raw_detection_box_builder.setIsTopSideTruncated(false);
            raw_detection_box_builder.setIsBottomSideTruncated(false);

            tracked_box_builder.setInitialized(true);
            tracked_box_builder.setTopLeftX(pole_obj.m_2d_origin.x * img_width);
            tracked_box_builder.setTopLeftY(
                pole_obj.m_2d_origin.y * img_height);
            tracked_box_builder.setBottomRightX(
                (pole_obj.m_2d_origin.x + pole_obj.m_2d_extent.x) * img_width);
            tracked_box_builder.setBottomRightY(
                (pole_obj.m_2d_origin.y + pole_obj.m_2d_extent.y) * img_height);
            tracked_box_builder.setConfidence(1.0f);  // 置信度设置为1.0
            tracked_box_builder.setIsLeftSideTruncated(false);  // 不确定是什么
            tracked_box_builder.setIsRightSideTruncated(false);
            tracked_box_builder.setIsTopSideTruncated(false);
            tracked_box_builder.setIsBottomSideTruncated(false);

            // 填充histInfoVector,包括rawSensorCaptureTimestamp、sensorPerceptionCaptureTimestamp和sensorPerceptionOutputTimestamp
            auto hist_Info_vector_builder = pole_builder.initHistInfoVector(1);
            auto hist_builder             = hist_Info_vector_builder[0];
            hist_builder.setSensorId(sensorId_1);
            hist_builder.setObstacleId(pole_obj.m_id);  // 暂时和trackerId一致

            // 将 aiSim 的微秒时间戳拆分为秒和纳秒
            auto sensor_timestamp_sec = nano_ts / 1000'000'000;
            auto sensor_timestamp_ns  = nano_ts % 1000'000'000;
            // 先填充所有时间戳均为一致
            hist_builder.getRawSensorCaptureTimestamp().setIsValid(true);
            hist_builder.getRawSensorCaptureTimestamp().setSec(
                sensor_timestamp_sec);
            hist_builder.getRawSensorCaptureTimestamp().setNsec(
                sensor_timestamp_ns);
            hist_builder.getSensorPerceptionCaptureTimestamp().setIsValid(true);
            hist_builder.getSensorPerceptionCaptureTimestamp().setSec(
                sensor_timestamp_sec);
            hist_builder.getSensorPerceptionCaptureTimestamp().setNsec(
                sensor_timestamp_ns);
            hist_builder.getSensorPerceptionOutputTimestamp().setIsValid(true);
            hist_builder.getSensorPerceptionOutputTimestamp().setSec(
                sensor_timestamp_sec);
            hist_builder.getSensorPerceptionOutputTimestamp().setNsec(
                sensor_timestamp_ns);
        }
    }

    // TrafficSignResult
    const auto& traffic_signs =
        bbox_msg->m_bounding_box_messages.m_traffic_signs;
    auto traffic_signs_build =
        perception_road_semantics_builder.initTrafficSignResults(0);
    // if (!traffic_signs.empty()) {
    //     auto traffic_signs_builder =
    //     perception_road_semantics_builder.initTrafficSignResults(traffic_signs.size());
    //     for (std::size_t i = 0; i < traffic_signs.size(); ++i) {
    //         const auto& traffic_sign = traffic_signs[i];
    //         auto traffic_sign_builder = traffic_signs_builder[i];
    //         /// 填充字段（未知）
    //     }
    // }

    // TrafficLightResult
    const auto& traffic_lights =
        bbox_msg->m_bounding_box_messages.m_traffic_lights;
    auto traffic_lights_builder =
        perception_road_semantics_builder.initTrafficLightResults(0);
    // if (!traffic_lights.empty()) {
    //     auto traffic_lights_builder =
    //     perception_road_semantics_builder.initTrafficLightResults(traffic_lights.size());
    //     for (std::size_t i = 0; i < traffic_lights.size(); ++i) {
    //         const auto& traffic_light = traffic_lights[i];
    //         auto traffic_light_builder = traffic_lights_builder[i];
    //         /// 填充字段（未知）
    //     }
    // }

    fov120_rs_pub_->Pub(std::move(road_semantics_msg));  // 120_semantics 10Hz
}
void PerceptionComponent::OnTickRoadSemantics30(uint64_t nano_ts) {
    // 构建要发布的 center_camera_fov30/road_semantics 消息
    auto road_semantics_msg = fov30_rs_pub_->NewMessage();
    auto msg_builder        = road_semantics_msg->MsgBuilder();
    msg_builder.getHeader().setSeq(count_);
    msg_builder.getHeader().getTime().setNanoSec(nano_ts);
    msg_builder.setFrameTimestampNs(nano_ts);
    msg_builder.setSensorId(sensorId_2);
    msg_builder.setSensorName("center_camera_fov30");
    msg_builder.getRoadSemantics().initTrafficLightResults(0);
    msg_builder.getRoadSemantics().initTrafficSignResults(0);
    msg_builder.getRoadSemantics().initRoadMarkerResults(0);
    msg_builder.getRoadSemantics().initBoardPoleResults(0);

    fov30_rs_pub_->Pub(std::move(road_semantics_msg));  // 30_semantics 10Hz
}
void PerceptionComponent::OnTickRoadGeometry(
    uint64_t nano_ts, const std::vector<LaneLine>& lanelines) {
    // 构建nv_cameras/road_geometry 消息
    auto road_geometry_msg    = road_geometry_pub_->NewMessage();
    auto perception_builder_3 = road_geometry_msg->MsgBuilder();

    perception_builder_3.getHeader().setSeq(count_);
    perception_builder_3.getHeader().getTime().setNanoSec(nano_ts);
    perception_builder_3.setFrameTimestampNs(nano_ts);
    perception_builder_3.setSensorId(sensorId_3);
    perception_builder_3.setSensorName("nv_cameras");
    perception_builder_3.getRoadGeometry().initStoplineResults(0);
    perception_builder_3.getRoadGeometry().initFreespaceResults(0);
    perception_builder_3.getRoadGeometry().initCrosswalkResults(0);
    perception_builder_3.getRoadGeometry().initSpeedBumpResults(0);
    perception_builder_3.getRoadGeometry().initHolisticPathResults(0);

    auto laneline_list_builder =
        perception_builder_3.getRoadGeometry().initLanelineResults(
            lanelines.size());

    for (size_t i = 0; i < lanelines.size(); ++i) {
        const auto& filtered_boundary = lanelines[i];
        auto        lane_line_builder = laneline_list_builder[i];

        lane_line_builder.setId(filtered_boundary.logical_id);
        lane_line_builder.setTrackId(filtered_boundary.logical_id);

        // 填充字段（未知）
        lane_line_builder.setTrackAge(getLaneAge(filtered_boundary.logical_id));
        lane_line_builder.setDistanceToLeftBumper(
            filtered_boundary.dist_to_left_bumper);
        lane_line_builder.setDistanceToRightBumper(
            filtered_boundary.dist_to_rigth_bumper);

        lane_line_builder.setLanelineWidth(15.0f);

        lane_line_builder.setColorId(2);
        lane_line_builder.setLanelineTypeId(filtered_boundary.props.line_type);
        lane_line_builder.setEdgeTypeId(filtered_boundary.props.edge_type);

        lane_line_builder.setLaneConfidence(1.0f);
        lane_line_builder.setColorConfidence(100.0f);
        lane_line_builder.setEdgeTypeConfidence(1.0f);
        lane_line_builder.setLanelineTypeConfidence(100.0f);
        lane_line_builder.setLanelineWidthConfidence(1.0f);

        // 取点
        const auto& start_p = filtered_boundary.points.front();
        const auto& end_p   = filtered_boundary.points.back();
        lane_line_builder.getStartPoint().setX(start_p.x);
        lane_line_builder.getStartPoint().setY(start_p.y);
        lane_line_builder.getEndPoint().setX(end_p.x);
        lane_line_builder.getEndPoint().setY(end_p.y);

        lane_line_builder.initImagePoints(0);

        auto world_points_builder = lane_line_builder.initWorldPointsReproj(
            filtered_boundary.points.size());

        for (size_t j = 0; j < filtered_boundary.points.size(); ++j) {
            const auto& point               = filtered_boundary.points[j];
            auto        world_point_builder = world_points_builder[j];
            world_point_builder.setX(point.x);
            world_point_builder.setY(point.y);
        }

        int fit_degree = 3;
        //有点问题，这里fitting包里面是2,但是poly的系数是4个，是3阶拟合
        lane_line_builder.setFittingDegree(fit_degree);

        const auto& coeffs = filtered_boundary.poly_coeffs;
        if (!coeffs.empty()) {
            auto poly_fit_coefficients =
                lane_line_builder.initPolyfitCoefficients(coeffs.size());
            for (size_t j = 0; j < coeffs.size(); ++j) {
                poly_fit_coefficients.set(j, coeffs[j]);
            }

        } else {
            LOG(INFO) << "poly_fit size 0";
        }

        auto junction_point = lane_line_builder.initJunctionPoints(0);
        lane_line_builder.setIsLineJunctionValid(false);
        lane_line_builder.setLaneCategory(0);
        lane_line_builder.setLineTypeId(0);
        lane_line_builder.setLineTypeConfidence(0.0f);
        lane_line_builder.setFittingType(0);
        lane_line_builder.setLanelineWidthLeft(0.0f);
        lane_line_builder.setLanelineWidthRight(0.0f);

        auto hist_info_vector  = lane_line_builder.initHistInfoVector(1);
        auto hist_info_builder = hist_info_vector[0];
        hist_info_builder.setSensorId(sensorId_3);
        hist_info_builder.setObstacleId(
            filtered_boundary.logical_id);  // 暂时和trackerId一致

        auto osi_timestamp_sec = nano_ts / 1000'000'000;
        auto osi_timestamp_ns  = nano_ts % 1000'000'000;

        hist_info_builder.getRawSensorCaptureTimestamp().setIsValid(true);
        hist_info_builder.getRawSensorCaptureTimestamp().setSec(
            osi_timestamp_sec);
        hist_info_builder.getRawSensorCaptureTimestamp().setNsec(
            osi_timestamp_ns);

        hist_info_builder.getSensorPerceptionCaptureTimestamp().setIsValid(
            true);
        hist_info_builder.getSensorPerceptionCaptureTimestamp().setSec(
            osi_timestamp_sec);
        hist_info_builder.getSensorPerceptionCaptureTimestamp().setNsec(
            osi_timestamp_ns);

        hist_info_builder.getSensorPerceptionOutputTimestamp().setIsValid(true);
        hist_info_builder.getSensorPerceptionOutputTimestamp().setSec(
            osi_timestamp_sec);
        hist_info_builder.getSensorPerceptionOutputTimestamp().setNsec(
            osi_timestamp_ns);
    }

    road_geometry_pub_->Pub(
        std::move(road_geometry_msg));  // nv_cameras/road_geometry 10Hz
}
void PerceptionComponent::OnTickFusionLane(
    uint64_t nano_ts, const std::vector<LaneLine>& lanelines) {
    // 构建fusionlane 消息
    auto fusionlane_msg        = fusion_lane_pub_->NewMessage();
    auto perception_builder_4  = fusionlane_msg->MsgBuilder();
    auto temp_fusion_timestamp = perception_builder_4.getTimestamp();
    temp_fusion_timestamp.setIsvalid(true);
    temp_fusion_timestamp.setSec(nano_ts / 1000'000'000);
    temp_fusion_timestamp.setNsec(nano_ts % 1000'000'000);
    perception_builder_4.getCoordinate().setIndex(0);         // WGS84=0
    perception_builder_4.getSensorid().setIndex(sensorId_3);  // 10

    auto fusionlane_list_builder =
        perception_builder_4.initLaneboundaryvector(lanelines.size());

    for (size_t i = 0; i < lanelines.size(); ++i) {
        const auto& filtered_boundary = lanelines[i];
        auto        lane_builder      = fusionlane_list_builder[i];

        lane_builder.setLaneid(filtered_boundary.logical_id);
        lane_builder.setLanepositionindex(filtered_boundary.logical_id);
        lane_builder.setConfidence(1.0f);
        lane_builder.setAvailability(1);

        // 取点
        const auto& start_p = filtered_boundary.points.front();
        const auto& end_p   = filtered_boundary.points.back();
        lane_builder.setRangestart(start_p.x);
        lane_builder.setRangeend(end_p.x);

        lane_builder.initLanetypevector(1);
        lane_builder.getLanetypevector()[0].getCutpoint().setX(start_p.x);
        lane_builder.getLanetypevector()[0].getCutpoint().setY(start_p.y);
        lane_builder.getLanetypevector()[0].getCutpoint().setZ(0.0f);
        lane_builder.getLanetypevector()[0].setType(
            toFusionLaneLineType(filtered_boundary.props.line_type));

        lane_builder.initLanecolorvector(1);
        lane_builder.getLanecolorvector()[0].getCutpoint().setX(start_p.x);
        lane_builder.getLanecolorvector()[0].getCutpoint().setY(start_p.y);
        lane_builder.getLanecolorvector()[0].getCutpoint().setZ(0.0f);
        lane_builder.getLanecolorvector()[0].setColor(
            filtered_boundary.props.line_color);

        lane_builder.initLanewidthvector(1);
        lane_builder.getLanewidthvector()[0].getCutpoint().setX(start_p.x);
        lane_builder.getLanewidthvector()[0].getCutpoint().setY(start_p.y);
        lane_builder.getLanewidthvector()[0].getCutpoint().setZ(0.0f);
        lane_builder.getLanewidthvector()[0].setWidth(
            filtered_boundary.props.line_width);
        lane_builder.getLanewidthvector()[0].setWidthleft(
            filtered_boundary.props.lane_width_left);
        lane_builder.getLanewidthvector()[0].setWidthright(
            filtered_boundary.props.lane_width_right);

        const auto& coeffs = filtered_boundary.poly_coeffs;
        if (!coeffs.empty()) {
            lane_builder.setC0(coeffs[0]);
            lane_builder.setC1(coeffs[1]);
            lane_builder.setC2(coeffs[2]);
            lane_builder.setC3(coeffs[3]);
        } else {
            LOG(INFO) << "poly_fit size 0";
        }

        auto osi_timestamp_sec = nano_ts / 1000'000'000;
        auto osi_timestamp_ns  = nano_ts % 1000'000'000;

        lane_builder.initHistinfo(1);  // 暂时和hist_info_builder一致
        auto fusion_hist_info_builder = lane_builder.getHistinfo()[0];
        fusion_hist_info_builder.getSensorid().setIndex(sensorId_3);
        fusion_hist_info_builder.setObstacleid(filtered_boundary.logical_id);
        fusion_hist_info_builder.getRawsensorcapturetimestamp().setIsvalid(
            true);
        fusion_hist_info_builder.getRawsensorcapturetimestamp().setSec(
            osi_timestamp_sec);
        fusion_hist_info_builder.getRawsensorcapturetimestamp().setNsec(
            osi_timestamp_ns);
        fusion_hist_info_builder.getSensorperceptioncapturetimestamp()
            .setIsvalid(true);
        fusion_hist_info_builder.getSensorperceptioncapturetimestamp().setSec(
            osi_timestamp_sec);
        fusion_hist_info_builder.getSensorperceptioncapturetimestamp().setNsec(
            osi_timestamp_ns);
        fusion_hist_info_builder.getSensorperceptionoutputtimestamp()
            .setIsvalid(true);
        fusion_hist_info_builder.getSensorperceptionoutputtimestamp().setSec(
            osi_timestamp_sec);
        fusion_hist_info_builder.getSensorperceptionoutputtimestamp().setNsec(
            osi_timestamp_ns);
        // fusion_hist_info_builder.getFusioncapturetimestamp().setIsvalid(true);
        // fusion_hist_info_builder.getFusioncapturetimestamp().setSec(osi_timestamp_sec);
        // fusion_hist_info_builder.getFusioncapturetimestamp().setNsec(osi_timestamp_ns);
        // fusion_hist_info_builder.getFusionoutputtimestamp().setIsvalid(true);
        // fusion_hist_info_builder.getFusionoutputtimestamp().setSec(osi_timestamp_sec);
        // fusion_hist_info_builder.getFusionoutputtimestamp().setNsec(osi_timestamp_ns);
    }

    fusion_lane_pub_->Pub(std::move(fusionlane_msg));  // fusion_lane 20hz
}

}  // namespace components
}  // namespace hil
