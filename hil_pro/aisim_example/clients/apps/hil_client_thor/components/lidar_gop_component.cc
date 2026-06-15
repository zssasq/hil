#include "lidar_gop_component.h"
#include <glog/logging.h>
#include <ostream>
#include <unordered_map>


namespace hil {
namespace components {
// namespace { // 匿名命名空间，存放辅助函数
// int16_t convertClassNameToLabel(const std::string& class_name) {
//     static const std::unordered_map<std::string, int16_t> class_label_map = {
//         {"Pedestrian", 1},
//         {"Car", 2},
//         {"Truck", 6},
//         {"Bus", 8},
//         {"Bicycle", 16},
//         {"Pole", 285}
//         // 可以在这里继续添加更多类型
//     };
//     auto it = class_label_map.find(class_name);
//     return it != class_label_map.end() ? it->second : 0;
// }
// } // namespace

// refer to /data/default_segmentation.json
// TYPE_UNKNOWN = 0
// VEHICLE = 1
// PEDESTRAIN = 2
// BIKE = 3
// VEHICLE_BUS = 4
// CONE = 5
// POLE = 6
// ISOLATION_BARREL = 7
// TRIANGLE_WARNING = 8
// ANIMAL = 9
// GATE_ROD = 10
// BARRIER = 11
// BARRICADE = 12
// CONSTRUCTION_SIGN = 13
// OBSTACLES = 14

std::unordered_map<std::string, int16_t> objectLabelMap = {
    {"ConeBarrel", 5},
    {"WaterBarrier", 6}, // 12
    {"RoadBox", 6}, // 14
    {"TrafficCone", 5},
    {"GuardRail", 6}, // 12
};

std::unordered_map<std::string, int16_t> objectSubtypeMap = {
    {"ConeBarrel", 0},
    {"WaterBarrier", 0},
    {"RoadBox", 0},
    {"TrafficCone", 0},
    {"GuardRail", 0},
};


bool LidarGopComponent::OnInit() {
    // context_->CreateSubscriber<BboxMessage>(
    //     "/sensors_camera/enc_front_main", [=](std::shared_ptr<BboxMessage> msg) {
    //         bbox_data_ptr_ = msg;
    //         // LOG(INFO) << "BBOX Msg, frame: " << *msg;
    //     });
    context_->CreateSubscriber<BboxMessage>(
        "/sensors_camera/enc_front_main", [this](std::shared_ptr<BboxMessage> msg) {
            this->OnBboxMessage(msg);
            // LOG(INFO) << "BBox Msg, frame seq : " << msg->m_sequence_number;
            // LOG(INFO) << "               count: " << msg->m_bounding_box_messages.m_objects.size();
        });

    context_->CreateSubscriber<MetaMessage>(
        "/sensors_camera/enc_front_main", [this](std::shared_ptr<MetaMessage> msg) {
            this->OnMetaMessage(msg);
            // LOG(INFO) << "Meta Msg, frame: " << *msg;
        });
    
    // perception_pub_0_ = context_->CreatePublisher<PerceptionMessage>("/perception/center_camera_fov120/env_odd");
    // perception_pub_1_ = context_->CreatePublisher<PerceptionMessage>("/perception/center_camera_fov120/road_semantics");
    // perception_pub_2_ = context_->CreatePublisher<PerceptionMessage>("/perception/center_camera_fov30/road_semantics");
    // perception_pub_3_ = context_->CreatePublisher<PerceptionMessage>("/perception/nv_cameras/road_geometry");
    lidar_gop_pub_  = context_->CreatePublisher<ObjectMsg>("/perception/lidar_gop/object");

    LOG(INFO) << "Lidar gop component initialized successfully.";
    return true;
}

// BoundingBox 消息的回调函数
void LidarGopComponent::OnBboxMessage(std::shared_ptr<BboxMessage> msg) {
    // 使用消息的序列号作为 Key，将消息存入 map
    received_data_[msg->m_sequence_number].bbox_msg = msg;
}

// ImageMetadata 消息的回调函数
void LidarGopComponent::OnMetaMessage(std::shared_ptr<MetaMessage> msg) {
    // 使用消息的序列号作为 Key，将消息存入 map
    // 当同一个 sequence_number 的 bbox_msg 和 meta_msg 都到达时，这一帧的数据就完整了
    received_data_[msg->m_sequence_number].meta_msg = msg;
}

// void LidarGopComponent::PrintFrmaeData() const {
//     LOG(INFO) << "[print] received_data_ contents:";
//     for (const auto& [seq, data] : received_data_) {
//         LOG(INFO) << "[seq] Sequence: " << seq ;
        
//         if (data.bbox_msg) {
//             LOG(INFO) << "[print] bbox_msg: valid";
//             // 这里可以添加 bbox_msg 的调试信息，比如 bounding box 数量等
//             LOG(INFO) << "[print] sequence 1: " << data.bbox_msg->m_sequence_number;
//         } else {
//             LOG(INFO) << "[print] bbox_msg: null";
//         }

//         if (data.meta_msg) {
//             LOG(INFO) << "[print] meta_msg: valid";
//             // 假设 ColorImage 有 width/height 字段
//             LOG(INFO) << "[print] sequence 2:" << data.meta_msg->m_sequence_number;
//         } else {
//             LOG(INFO) << "[print] meta_msg: null";
//         }
//     }
// }


bool LidarGopComponent::OnTick(uint64_t nano_ts)
{
    // 遍历待处理的 map，检查是否有完整的帧数据
    uint64_t frame_to_process_seq = 0;
    for (const auto& [seq, data] : received_data_) {
        // LOG(INFO) << "[print] sequence in received_data: " << seq;
        if (data.bbox_msg && data.meta_msg) {
            frame_to_process_seq = seq;
            // LOG(INFO) << "frame checking, seq = " << frame_to_process_seq << " total size=" << received_data_.size();
            // break; // 不需要break，直到找到最后一个index
        }
    }
    // 如果没有完整的帧数据，直接返回
    // if (frame_to_process_seq == 0) {
    if (received_data_.size() == 0) {
        LOG(INFO) << "No complete frame data to process.";
        return false;
    }
    // 取出完整的数据并从map中删除
    auto data_process = received_data_[frame_to_process_seq-1];
    // received_data_.erase(frame_to_process_seq);
    const auto& bbox_msg = data_process.bbox_msg;
    const auto& meta_msg = data_process.meta_msg;
    if (!bbox_msg) {
        LOG(INFO) << "bbox_msg is null";
        return false;
    }

    //构建要发布的消息
    auto lidar_gop_msg_ = lidar_gop_pub_->NewMessage();
    auto lidar_gop_builder_ = lidar_gop_msg_->MsgBuilder();

    lidar_gop_builder_.getHeader().getTime().setNanoSec(nano_ts);
    lidar_gop_builder_.getHeader().setSeq(count_);

    lidar_gop_builder_.setFrameTimestampNs(nano_ts);

    lidar_gop_builder_.setSensorId(13);

    int bbox_obj_counts = static_cast<int>(bbox_msg->m_bounding_box_messages.m_objects.size());
    // size_t bbox_obj_counts = bbox_msg->m_bounding_box_messages.m_objects.size();
    LOG(INFO) << "number of bbox_msg objects: " << bbox_obj_counts;
    if (bbox_obj_counts <= 0 || bbox_obj_counts > 1000) {
        LOG(INFO) << "bbbox obj counts invalid = " << bbox_obj_counts;
        auto lidar_gop_objlist = lidar_gop_builder_.initPerceptionObjectList(0); // number of detected objs
    }
    else {
        auto lidar_gop_objlist = lidar_gop_builder_.initPerceptionObjectList(bbox_obj_counts); // number of detected objs
        for (int i = 0; i < bbox_obj_counts; ++i) {
            auto obj = lidar_gop_objlist[i];
            // @0 sensorId :Int16;
            // LOG(INFO) << "sensor name: " << fusion_data_ptr_->m_name;
            obj.setSensorId(13); // use const value representing "fusion_sensor"

            // @1 label :Int16;
            // LOG(INFO) << "sensor label: " << fusion_data_ptr_->m_objects[i].m_class;
            obj.setLabel(objectLabelMap[bbox_msg->m_bounding_box_messages.m_objects[i].m_class]); //[obj.m_class_id](confirm list)
            LOG(INFO) << "Lidar Object class: " << bbox_msg->m_bounding_box_messages.m_objects[i].m_class;
            LOG(INFO) << "Lidar GOP Label: " << objectLabelMap[bbox_msg->m_bounding_box_messages.m_objects[i].m_class];

            // @2 typeConfidence :Float32;
            obj.setTypeConfidence(0.8); // record data
            
            // @3 existenceConfidence :Float32;
            obj.setExistenceConfidence(0); // record data

            // @4 generalObjectProbilibty :Float32;
            obj.setGeneralObjectProbilibty(0); // record data

            // @5 subtype :Int16; fusion_data_ptr_->m_objects[i].m_class
            obj.setSubtype(objectSubtypeMap[bbox_msg->m_bounding_box_messages.m_objects[i].m_class]);
            LOG(INFO) << "Lidar GOP Subtype : " << objectSubtypeMap[bbox_msg->m_bounding_box_messages.m_objects[i].m_class];

            // @6
            // obj.initSubTypeProbs(0); // record data, empty list

            // @7 :Int32; [obj.m_id]
            // LOG(INFO) << "obj ID: " << fusion_data_ptr_->m_objects[i].m_id;
            obj.setTrackId(bbox_msg->m_bounding_box_messages.m_objects[i].m_id); 

            // @8 :Float32; [obj.m_age]
            // LOG(INFO) << "obj age: " << fusion_data_ptr_->m_objects[i].m_age.count() / 1'000'000.0f;
            obj.setTrackAgeTimeSecond(0); 

            // @9 :UInt64; [0]
            obj.setLastMeasureUpdateTimestampNs(0); // record data

            // @10 :UInt64; [nsTimestamp]
            obj.setCurrentPredictionTimestampNs(nano_ts); // record data

            // @11 :SizeInfo;
            obj.getSizeInfo().setIsValid(1);
            obj.getSizeInfo().getSize().setX(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_extent.x);
            obj.getSizeInfo().getSize().setY(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_extent.y);
            obj.getSizeInfo().getSize().setZ(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_extent.z);
            // obj.getSizeInfo().getSizeUncertainty().getX().setX(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getX().setY(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getX().setZ(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getY().setX(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getY().setY(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getY().setZ(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getZ().setX(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getZ().setY(0); // record data
            // obj.getSizeInfo().getSizeUncertainty().getZ().setZ(0); // record data

            // @12 :PolygonBox;
            // obj.getPolygonBox().setIsValid(0); // record data
            // auto objpolygons = obj.getPolygonBox().initPolygonContour(4);
            // auto corners4 = ComputeBoundingBox4(fusion_data_ptr_->m_objects[i].m_body_position, 
            //                                     fusion_data_ptr_->m_objects[i].m_bounding_box, 
            //                                     fusion_data_ptr_->m_objects[i].m_orientation);
            // for (int j = 0; j < 4; ++j) {
            //     auto plg = objpolygons[j];
            //     plg.setX(corners4[j].x);
            //     plg.setY(corners4[j].y);
            // }
            // obj.getPolygonBox().setHeightLowerSurface(-1); // record data
            // obj.getPolygonBox().setHeightUpperSurface(0); // record data

            // @13 :DirectionInfo;
            obj.getDirectionInfo().setIsValid(0);
            obj.getDirectionInfo().getDirectionYpr().setX(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_orientation_deg.yaw);
            obj.getDirectionInfo().getDirectionYpr().setY(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_orientation_deg.roll);
            obj.getDirectionInfo().getDirectionYpr().setZ(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_orientation_deg.pitch);
            // obj.getDirectionInfo().getDirectionYprUncertainty().getX().setX(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getX().setY(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getX().setZ(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getY().setX(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getY().setY(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getY().setZ(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getZ().setX(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getZ().setY(0); // record data
            // obj.getDirectionInfo().getDirectionYprUncertainty().getZ().setZ(0); // record data
            obj.getDirectionInfo().setYaw(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_orientation_deg.yaw);
            obj.getDirectionInfo().setYawUncertainty(0); // record data
            obj.getDirectionInfo().setYawRate(0); // record data, use "float m_yaw_rate_rps{ 0.0f };" in vehicle sensor if need
            obj.getDirectionInfo().setYawRateUncertainty(0); // record data

            // @14 :BirdViewCorners; [missing]
            // obj.setBvCorners(0);

            // @15 :MotionInfo;
            obj.getMotionInfo().setIsValid(0); // record data
            obj.getMotionInfo().setMotionStatus(0); // record data
            obj.getMotionInfo().getCenter().setX(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_origin.x);
            obj.getMotionInfo().getCenter().setY(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_origin.y);
            obj.getMotionInfo().getCenter().setZ(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_origin.z);
            // obj.getMotionInfo().getCenterUncertainty().getX().setX(0);
            // obj.getMotionInfo().getCenterUncertainty().getX().setY(0);
            // obj.getMotionInfo().getCenterUncertainty().getX().setZ(0); // record data
            // obj.getMotionInfo().getCenterUncertainty().getY().setX(0);
            // obj.getMotionInfo().getCenterUncertainty().getY().setY(0);
            // obj.getMotionInfo().getCenterUncertainty().getY().setZ(0); // record data
            // obj.getMotionInfo().getCenterUncertainty().getZ().setX(0); // record data
            // obj.getMotionInfo().getCenterUncertainty().getZ().setY(0); // record data
            // obj.getMotionInfo().getCenterUncertainty().getZ().setZ(0); // record data
            // obj.getMotionInfo().getVelocity().setX(0);
            // obj.getMotionInfo().getVelocity().setY(0);
            // obj.getMotionInfo().getVelocity().setZ(0); // record data
            // obj.getMotionInfo().getVelocityUncertainty().getX().setX(0);
            // obj.getMotionInfo().getVelocityUncertainty().getX().setY(0);
            // obj.getMotionInfo().getVelocityUncertainty().getX().setZ(0); // record data
            // obj.getMotionInfo().getVelocityUncertainty().getY().setX(0);
            // obj.getMotionInfo().getVelocityUncertainty().getY().setY(0);
            // obj.getMotionInfo().getVelocityUncertainty().getY().setZ(0); // record data
            // obj.getMotionInfo().getVelocityUncertainty().getZ().setX(0); // record data
            // obj.getMotionInfo().getVelocityUncertainty().getZ().setY(0); // record data
            // obj.getMotionInfo().getVelocityUncertainty().getZ().setZ(0); // record data
            // obj.getMotionInfo().getAcceleration().setX(0);
            // obj.getMotionInfo().getAcceleration().setY(0);
            // obj.getMotionInfo().getAcceleration().setZ(0); // record data
            // obj.getMotionInfo().getAccelerationUncertainty().getX().setX(0);
            // obj.getMotionInfo().getAccelerationUncertainty().getX().setY(0);
            // obj.getMotionInfo().getAccelerationUncertainty().getX().setZ(0); // record data
            // obj.getMotionInfo().getAccelerationUncertainty().getY().setX(0);
            // obj.getMotionInfo().getAccelerationUncertainty().getY().setY(0);
            // obj.getMotionInfo().getAccelerationUncertainty().getY().setZ(0); // record data
            // obj.getMotionInfo().getAccelerationUncertainty().getZ().setX(0); // record data
            // obj.getMotionInfo().getAccelerationUncertainty().getZ().setY(0); // record data
            // obj.getMotionInfo().getAccelerationUncertainty().getZ().setZ(0); // record data
            obj.getMotionInfo().getJerk().setX(0); // record data
            obj.getMotionInfo().getJerk().setY(0); // record data
            obj.getMotionInfo().getJerk().setZ(0); // record data
            // obj.getMotionInfo().getJerkUncertainty().getX().setX(0);
            // obj.getMotionInfo().getJerkUncertainty().getX().setY(0);
            // obj.getMotionInfo().getJerkUncertainty().getX().setZ(0); // record data
            // obj.getMotionInfo().getJerkUncertainty().getY().setX(0);
            // obj.getMotionInfo().getJerkUncertainty().getY().setY(0);
            // obj.getMotionInfo().getJerkUncertainty().getY().setZ(0); // record data
            // obj.getMotionInfo().getJerkUncertainty().getZ().setX(0); // record data
            // obj.getMotionInfo().getJerkUncertainty().getZ().setY(0); // record data
            // obj.getMotionInfo().getJerkUncertainty().getZ().setZ(0); // record data

            obj.getMotionInfo().setVelocityHeading(bbox_msg->m_bounding_box_messages.m_objects[i].m_3d_orientation_deg.yaw); // record data
            obj.getMotionInfo().setVelocityHeadingUncertainty(0); // record data
            obj.getMotionInfo().setVelocityHeadingRate(0); // record data
            obj.getMotionInfo().setVelocityHeadingRateUncertainty(0); // record data
            // obj.getMotionInfo().getRelativeVelocity().setX(0);
            // obj.getMotionInfo().getRelativeVelocity().setY(0);
            // obj.getMotionInfo().getRelativeVelocity().setZ(0);

            //  @16 motionStatus:Int16;
            obj.setMotionStatus(0); // record data
            
            // motionUnknownScore @17 :Float32;
            obj.setMotionUnknownScore(0); // no clear definition

            // motionStaticScore @18 :Float32;
            obj.setMotionStaticScore(0); // no clear definition

            // motionStoppedScore @19 :Float32;
            obj.setMotionStoppedScore(0); // no clear definition

            // motionMovingScore @20 :Float32;
            obj.setMotionMovingScore(0); // no clear definition

            // motionCrossingScore @21 :Float32;
            obj.setMotionCrossingScore(0); // no clear definition
        
            // maintenanceStatus @22 :Int16;
            obj.setMaintenanceStatus(0); // record data

            // occlusionStatus @23 :Int16;
            obj.setOcclusionStatus(0); // record data

            // sensorSource @24 :Int16;
            obj.setSensorSource(0); // record data

            // generalMergeInfo @25 :GeneralMergeInfo;
            // obj.getGeneralMergeInfo().setIsValid(1); // record data
            // obj.getGeneralMergeInfo().setMergeState(-1); // record data
            // obj.getGeneralMergeInfo().setMergeId(184467440); // record data
            // obj.getGeneralMergeInfo().setSplitId(184467440); // record data

            // feature @26 :List(ModelOutputFeature); [missing]
            // obj.set

            // # ModelOutputFeatures
            // cameraBboxInfo @27 :CameraBBox2DInfo; [missing]
            // obj.set

            // # CameraBBox2DInfo
            // bboxMotionInfo @28 :Bbox2DMotionInfo; [missing]
            // # Bbox2DMotionInfo
            // enum DerivedType {
            // # Derived types
            // # only for visualization
            // ## Shared: NonAutomobileVehicle Pedestrian Automobile
            //     cameraNonVehicle @0;
            //     cameraPedestrian @1;
            //     cameraVehicle @2;
            //     cameraStaticObstacle @3;
            //     lidarObject @4;
            //     radarObject @5;
            //     fusionObject @6;
            //     cameraTrafficlight @7;
            //     cameraTrafficsign @8;
            // }
            // obj.set

            // derivedtype @29 :DerivedType;
            obj.setDerivedtype(::senseAD::msg::perception::Object::DerivedType::CAMERA_NON_VEHICLE);// record data

            // attribute @30 :BaseCameraAttribute; [missing]
            // obj.set
            
            // automobileLightStatus @31 :AutomobileLightStatus;  
            // obj.getAutomobileLightStatus().setLeftTurn(-1); // record data
            // obj.getAutomobileLightStatus().setRightTurn(-1); // record data
            // obj.getAutomobileLightStatus().setHazard(-1); // record data
            // obj.getAutomobileLightStatus().setBrake(-1); // record data
            // obj.getAutomobileLightStatus().setLeftTurnConfidence(0); // record data
            // obj.getAutomobileLightStatus().setRightTurnConfidence(0); // record data
            // obj.getAutomobileLightStatus().setHazardConfidence(0); // record data
            // obj.getAutomobileLightStatus().setBrakeConfidence(0); // record data

            // isRightEdgeDetected @32 :Bool; 
            obj.setIsRightEdgeDetected(0); // record data
            
            // rightEdgeLine @33 :Vector4i;  [missing]
            // obj.set
            
            // nonAutomobileVehicleLightStatus @34 :NonAutomobileVehicleLightStatus; [missing]
            // obj.set
            
            // isWithPed @35 :Bool;
            obj.setIsWithPed(0); // record data
            
            // umbrella @36 :Int8;
            obj.setUmbrella(0); // record data
            
            // call @37 :Int8; 
            obj.setCall(0); // record data
            
            // phone @38 :Int8;
            obj.setPhone(0); // record data
            
            // wave @39 :Int8;
            obj.setWave(0); // record data
            
            // standing @40 :Int8;
            obj.setStanding(0); // record data
            
            // upperBodyDirection @41 :Point2f; [missing]
            // obj.set

            // lowerBodyDirection @42 :Point2f; [missing]
            // obj.set
            
            // faceDirection @43 :Point2f; [missing]
            // obj.set
            
            // intention @44 :PedestrianIntention; [missing]
            // obj.set
            
            // isOnBike @45 :Bool;
            obj.setIsOnBike(0); // record data
            
            // depthPoint @46 :DepthDetPoint; [missing]
            // obj.set
            
            // odRdInfo @47 :ObjectLaneAssignments; [missing]
            // obj.set
            
            // debugInfo @48 :CameraDebugInfo; [missing]
            // obj.set
            
            // pointCloudTimestampNs @49 :UInt64; [0]
            obj.setPointCloudTimestampNs(0); // record data
            
            // trackRange @50 :Float64; [0]
            obj.setTrackRange(0); // record data
            
            // trackRangeRate @51 :Float64; [0]
            obj.setTrackRangeRate(0); // record data
            
            // trackRangeAccelRate @52 :Float64; [0]
            obj.setTrackRangeAccelRate(0); // record data
            
            // trackLatRate @53 :Float64; [0]
            obj.setTrackLatRate(0); // record data
            
            // matchedSensorObjectInfo @54 :List(MatchedSensorObjectInfo); [empty]
            // obj.initMatchedSensorObjectInfo(0);

            // colorLabel @55 :UInt16; [0]
            obj.setColorLabel(0); // record data

            // automobileDoorStatus @56 :AutomobileDoorStatus;
            // obj.getAutomobileDoorStatus().setBboxValidity(-2); // record data
            // obj.getAutomobileDoorStatus().setLeftDoorStatus(-2); // record data
            // obj.getAutomobileDoorStatus().setRightDoorStatus(-2); // record data
            // obj.getAutomobileDoorStatus().setRearDoorStatus(-2); // record data

            // histInfo @57 :List(Header.HistInfo);
            obj.initHistInfo(0);

            // trackStatus @58 :UInt8; [2 or 3]
            obj.setTrackStatus(2); // record data

            // sensorIdBox @59 :List(Internal2DBBox); [missing]
            auto lidar_gop_sensor_idbox = obj.initSensorIdBox(2);
            for (int k = 0; k <2; ++k) {
                auto sensor_idbox = lidar_gop_sensor_idbox[k];
                sensor_idbox.setSensorId(0);
                sensor_idbox.setTopLeftX(0);
                sensor_idbox.setTopLeftY(0);
                sensor_idbox.setBottomRightX(0);
                sensor_idbox.setBottomRightY(0);
                sensor_idbox.setIsLeftSideTruncated(0);
                sensor_idbox.setIsRightSideTruncated(0);
                sensor_idbox.setIsTopSideTruncated(0);
                sensor_idbox.setIsBottomSideTruncated(0);
            }            

            // motionState @60 :Int8;  [?0]
            obj.setMotionState(0); // record data

            // carDoorState  @61 :Int8; [0]
            obj.setCarDoorState(0); // record data

        }
    }

    received_data_.clear();

    lidar_gop_pub_->Pub(std::move(lidar_gop_msg_));
    
    count_++;
    return true;
}
} // namespace components
} // namespace hil



