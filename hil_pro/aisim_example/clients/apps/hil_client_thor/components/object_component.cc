#include "components/object_component.h"

#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

// #include <ad_msg_idl/perception/perception.capnp.h>
// #include "perception.capnp.h"

#include <ostream>

// Q:
// 1)
// 13 :DirectionInfo, DirectionYpr和yaw有啥联系
// 2)
// obj.setMotionUnknownScore(0);
// obj.setMotionStaticScore(0); // no clear definition
// obj.setMotionStoppedScore(0); // no clear definition
// obj.setMotionMovingScore(0); // no clear definition
// obj.setMotionCrossingScore(0); // no clear definition
// 3)
// histInfo @57定义逻辑


// refer to /data/default_segmentation.json
std::unordered_map<std::string, int16_t> objectLabelMap = {
    // {"UNKNOWN", 0},
    {"Pedestrian", 1}, // PEDESTRIAN -> 11: Pedestrian
    // {"VEHICLE", 2},
    {"Car", 2}, // VEHICLE_CAR -> 13: Car
    // {"VEHICLE_SUV", 4},
    {"Van", 2}, // VEHICLE_VAN -> 21: Van
    {"Truck", 2}, // VEHICLE_TRUCK -> 14: Truck
    // {"VEHICLE_PICKUP_TRUCK", 7},
    {"Bus", 2}, // VEHICLE_BUS -> 15: Bus
    // {"VEHICLE_TAXI", 9},
    // {"VEHICLE_EMERGENCY", 10},
    // {"VEHICLE_SCHOOL_BUS", 11},
    // {"VEHICLE_OTHERS", 12},
    // {"VEHICLE_END", 13},
    {"Rider", 14}, // BIKE -> 12: Rider
    // {"NO_PERSON_VEHICLE", 15},
    {"Bicycle", 14}, // BIKE_BICYCLE -> 18: Bicycle
    {"Motorcycle", 14}, // BIKE_BICYCLE -> 18: Bicycle
    // {"BIKE_BIKEBIG", 17},
    // {"BIKE_BIKESMALL", 18},
    // {"BIKE_END", 19},
    // {"TRAFFICLIGHT_ALL", 20},
    // {"TRAFFICLIGHT_END", 64},
    // {"TRAFFICSIGN_ALL", 65},
    // {"TRAFFICSIGN_END", 135},
    // {"OBSTACLE_ALL", 136},
    // {"OBSTACLE_END", 150},
    // {"ROADMARKER_ALL", 151},
    // {"ROADMARKER_END", 162}
};

std::unordered_map<std::string, int16_t> objectSubtypeMap = {
    // {"UNKNOWN", 0},
    {"Pedestrian", 1}, // PEDESTRIAN
    // {"VEHICLE", 2},
    {"Car", 3}, // VEHICLE_CAR
    // {"VEHICLE_SUV", 4},
    {"Van", 6}, // VEHICLE_VAN
    {"Truck", 6}, // VEHICLE_TRUCK
    // {"VEHICLE_PICKUP_TRUCK", 7},
    {"Bus", 8}, // VEHICLE_BUS
    // {"VEHICLE_TAXI", 9},
    // {"VEHICLE_EMERGENCY", 10},
    // {"VEHICLE_SCHOOL_BUS", 11},
    // {"VEHICLE_OTHERS", 12},
    // {"VEHICLE_END", 13},
    {"Rider", 14}, // BIKE
    // {"NO_PERSON_VEHICLE", 15},
    {"Bicycle", 16}, // BIKE_BICYCLE
    // {"BIKE_BIKEBIG", 17},
    // {"BIKE_BIKESMALL", 18},
    // {"BIKE_END", 19},
    // {"TRAFFICSIGN_ALL", 65},
    // {"OBSTACLE_ALL", 136},
    // {"GATE", 137},
    // {"TRAIN", 138},
    // {"WARNING_PILLAR", 139},
    // {"ROAD_CONE", 140},
    // {"WARNING_TRIANGLE", 141},
    // {"WARNING_FLARE", 142},
    // {"POLE", 143},
    // {"OBSTALE_ARROW_LEFT", 144},
    // {"OBSTALE_ARROW_RIGHT", 145},
    // {"CUSHION_DRUM_C", 146},
    // {"CUSHION_DRUM_R", 147},
    // {"GUARDRAIL", 148},
    // {"RAINWAY_GATE", 149},
    // {"OBSTACLE_END", 150},
    // {"OBJECT_ALL", 164},
    // {"VEHICLE_ADAS_CAR", 165},
    // {"VEHICLE_ADAS_VAN", 166},
    // {"VEHICLE_ADAS_SMALL_TRUCK", 167},
    // {"VEHICLE_ADAS_BIG_TRUCK", 168},
    // {"VEHICLE_ADAS_SUV", 169},
    // {"VEHICLE_ADAS_MOTOR_COACH", 170},
    // {"VEHICLE_ADAS_ZTE_BUS", 171},
    // {"VEHICLE_ADAS_MPV", 172},
    // {"VEHICLE_ADAS_TRICYCLE", 173},
    // {"VEHICLE_ADAS_CYCLE_CAR", 174},
    // {"VEHICLE_ADAS_OTHERS", 175},
    {"Motorcycle", 176},
    // {"CYCLIST", 177},
    // {"ANIMAL_ALL", 178},
    // {"ANIMAL_CAT", 179},
    // {"ANIMAL_DOG", 180},
    // {"ANIMAL_COW", 181},
    // {"ANIMAL_END", 182},
    // {"STRAIGHT_POLE", 285},
    // {"OTHER_POLE", 286},
    // {"TRAFFIC_BOARD", 287},
    // {"CONSTRUCTION_AHEAD", 288},
    // {"CONSTRUCTIONSIGN_CLOSURES", 289},
    // {"CONSTRUCTIONSIGN_R_LANE_CLOSURES", 290},
    // {"CONSTRUCTIONSIGN_L_LANE_CLOSURES", 291},
    // {"CONSTRUCTIONSIGN_TURN_R", 292},
    // {"CONSTRUCTIONSIGN_TURN_L", 293},
    // {"OBSTACLE_ISOLATION_BARREL", 294},
    // {"OBSTACLE_BARRIER", 295},
    // {"OBSTACLE_CONE", 296},
    // {"OBSTACLE_WARNING_POLE", 297},
    // {"OBSTACLE_COLLISION_BUCKET", 298},
    // {"OBSTACLE_CONSTRUCTION_SIGN", 299},
    // {"OBSTACLE_WARNING_TRIANGLE", 300},
    // {"PEDESTRIAN_TRAFFIC_POLICE", 350},
    // {"PEDESTRIAN_CHILD", 351},
    // {"PEDESTRAIN_FAKE", 352},
    // {"VEHICLE_POLICE", 400},
    // {"VEHICLE_PICKUP", 401},
    // {"VEHICLE_TRAILER", 402},
    // {"VEHICLE_RUBBISH", 403},
    // {"VEHICLE_AMBULANCE", 404},
    // {"VEHICLE_MULTI_STAGE", 405},
    // {"VEHICLE_FIRE_TRUCK", 406},
    // {"VEHICLE_LIVESTOCK", 407},
    // {"VEHICLE_TRICYCLE", 408},
    // {"VEHICLE_CAR_FAKE", 409},
    // {"VEHICLE_SUV_FAKE", 410},
    // {"VEHICLE_TRUCK_FAKE", 411},
    // {"VEHICLE_BUS_FAKE", 412},
    // {"VEHICLE_OTHERS_FAKE", 413},
    // {"BIKE_FAKE", 500},
    // {"CONSTRUCTIONSIGN", 550},
    // {"OBSTACLE_BARRICADE", 560},
    // {"OBSTACLE_GATE_ROD", 561},
    // {"OBSTACLE_GATE_ROD_OPEN", 562},
    // {"OBSTACLE_GATE_ROD_CLOSED", 563}
};

namespace asapi = aim::sim::api;

std::vector<asapi::float3> ComputeBoundingBox4(const asapi::float3& pos, const asapi::float3& size, const asapi::rotation_ypr& orientation) {
    std::vector<asapi::float3> corners;
    
    float hx = size.x / 2.0f;
    float hy = size.y / 2.0f;

    float yaw = orientation.yaw;
    float cos_yaw = std::cos(yaw);
    float sin_yaw = std::sin(yaw);

    std::vector<asapi::float3> local_corners = {
        { hx,  hy, 0}, { hx, -hy, 0},
        {-hx, -hy, 0}, {-hx,  hy, 0}
    };

    for (const auto& pt : local_corners) {
        float x = pt.x * cos_yaw - pt.y * sin_yaw;
        float y = pt.x * sin_yaw + pt.y * cos_yaw;
        corners.push_back({x + pos.x, y + pos.y, pos.z});
    }

    return corners;
}

std::vector<asapi::float3> ComputeBoundingBox8(const asapi::float3& pos, const asapi::float3& size, const asapi::rotation_ypr& orientation) {
    std::vector<asapi::float3> corners;

    float hx = size.x / 2.0f; // half length
    float hy = size.y / 2.0f; // half width
    float hz = size.z / 2.0f; // half height

    float yaw = orientation.yaw; // only yaw for planar rotation
    float cos_yaw = std::cos(yaw);
    float sin_yaw = std::sin(yaw);

    std::vector<asapi::float3> local_corners = {
        { hx,  hy,  hz}, { hx, -hy,  hz},
        {-hx, -hy,  hz}, {-hx,  hy,  hz},
        { hx,  hy, -hz}, { hx, -hy, -hz},
        {-hx, -hy, -hz}, {-hx,  hy, -hz},
    };

    for (const auto& pt : local_corners) {
        // Yaw rotation (around Z)
        float x = pt.x * cos_yaw - pt.y * sin_yaw;
        float y = pt.x * sin_yaw + pt.y * cos_yaw;
        float z = pt.z;

        corners.push_back({x + pos.x, y + pos.y, z + pos.z});
    }

    return corners;
}


namespace hil {
namespace components {

bool ObjectComponent::OnInit() {
    context_->CreateSubscriber<assfi::FusionMessage>(
        "/fusion/fusion_sensor",
        [=](std::shared_ptr<assfi::FusionMessage> msg) {
            fusion_data_ptr_ = msg;
            // LOG(INFO) << "Fusion Msg, frame: " << *msg;
        });

    fusion_pub_  = context_->CreatePublisher<ObjectMsg>("/perception/fusion/object");

    return true;
}


bool ObjectComponent::OnTick(uint64_t nano_ts) {
    if (!fusion_data_ptr_) {
        LOG(INFO) << "Waiting, fusion_data_ptr_ "
                     "has nullptr.";
        return false;
    }

    auto fusion_msg     = fusion_pub_->NewMessage();
    auto fusion_builder = fusion_msg->MsgBuilder();

    fusion_builder.getHeader().getTime().setNanoSec(nano_ts);
    fusion_builder.getHeader().setSeq(count_);
    fusion_builder.getHeader().setFrameId("to_be_fill"); // TBD

    fusion_builder.setFrameTimestampNs(nano_ts - 90000000);

    fusion_builder.setSensorId(12); // TBD [msg.m_name](string->int16)

    LOG(INFO) << "number of fusion objects: " << fusion_data_ptr_->m_objects.size();
    if (fusion_data_ptr_->m_objects.size() == 0) {
        auto fusion_objlist = fusion_builder.initPerceptionObjectList(0); // number of detected objs
    }
    else {
        auto fusion_objlist = fusion_builder.initPerceptionObjectList(fusion_data_ptr_->m_objects.size()); // number of detected objs
        for (int i = 0; i < fusion_data_ptr_->m_objects.size(); ++i) {
            auto obj = fusion_objlist[i];
            // @0 sensorId :Int16;
            // LOG(INFO) << "sensor name: " << fusion_data_ptr_->m_name;
            obj.setSensorId(12); // use const value representing "fusion_sensor"

            // @1 label :Int16;
            // LOG(INFO) << "sensor label: " << fusion_data_ptr_->m_objects[i].m_class;
            obj.setLabel(objectLabelMap[fusion_data_ptr_->m_objects[i].m_class]); //[obj.m_class_id](confirm list)
            LOG(INFO) << "Object class: " << fusion_data_ptr_->m_objects[i].m_class;
            LOG(INFO) << "Fusion label: " << objectLabelMap[fusion_data_ptr_->m_objects[i].m_class];

            // @2 typeConfidence :Float32;
            obj.setTypeConfidence(1); // record data
            
            // @3 existenceConfidence :Float32;
            obj.setExistenceConfidence(0.85); // record data

            // @4 generalObjectProbilibty :Float32;
            obj.setGeneralObjectProbilibty(-1); // record data

            // @5 subtype :Int16;
            obj.setSubtype(objectSubtypeMap[fusion_data_ptr_->m_objects[i].m_class]);
            LOG(INFO) << "Fusion Subtype: " << objectSubtypeMap[fusion_data_ptr_->m_objects[i].m_class];

            // // @6
            obj.initSubTypeProbs(0); // record data, empty list

            // @7 :Int32; [obj.m_id]
            // LOG(INFO) << "obj ID: " << fusion_data_ptr_->m_objects[i].m_id;
            obj.setTrackId(fusion_data_ptr_->m_objects[i].m_id); 

            // @8 :Float32; [obj.m_age]
            // LOG(INFO) << "obj age: " << fusion_data_ptr_->m_objects[i].m_age.count() / 1'000'000.0f;
            obj.setTrackAgeTimeSecond(fusion_data_ptr_->m_objects[i].m_age.count() / 1'000'000.0f); 

            // @9 :UInt64; [0]
            obj.setLastMeasureUpdateTimestampNs(0); // record data

            // @10 :UInt64; [nsTimestamp]
            obj.setCurrentPredictionTimestampNs(nano_ts); // record data

            // @11 :SizeInfo;
            obj.getSizeInfo().setIsValid(1);
            obj.getSizeInfo().getSize().setX(fusion_data_ptr_->m_objects[i].m_bounding_box.y);
            obj.getSizeInfo().getSize().setY(fusion_data_ptr_->m_objects[i].m_bounding_box.x);
            obj.getSizeInfo().getSize().setZ(fusion_data_ptr_->m_objects[i].m_bounding_box.z);
            obj.getSizeInfo().getSizeUncertainty().getX().setX(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getX().setY(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getX().setZ(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getY().setX(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getY().setY(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getY().setZ(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getZ().setX(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getZ().setY(0); // record data
            obj.getSizeInfo().getSizeUncertainty().getZ().setZ(0); // record data

            // @12 :PolygonBox;
            obj.getPolygonBox().setIsValid(0); // record data
            auto objpolygons = obj.getPolygonBox().initPolygonContour(4);
            auto corners4 = ComputeBoundingBox4(fusion_data_ptr_->m_objects[i].m_body_position, 
                                                fusion_data_ptr_->m_objects[i].m_bounding_box, 
                                                fusion_data_ptr_->m_objects[i].m_orientation);
            for (int j = 0; j < 4; ++j) {
                auto plg = objpolygons[j];
                plg.setX(corners4[j].x);
                plg.setY(corners4[j].y);
            }
            obj.getPolygonBox().setHeightLowerSurface(-1); // record data
            obj.getPolygonBox().setHeightUpperSurface(0); // record data

            // @13 :DirectionInfo;
            obj.getDirectionInfo().setIsValid(1);
            obj.getDirectionInfo().getDirectionYpr().setX(fusion_data_ptr_->m_objects[i].m_orientation.yaw);
            obj.getDirectionInfo().getDirectionYpr().setY(fusion_data_ptr_->m_objects[i].m_orientation.pitch);
            obj.getDirectionInfo().getDirectionYpr().setZ(fusion_data_ptr_->m_objects[i].m_orientation.roll);
            obj.getDirectionInfo().getDirectionYprUncertainty().getX().setX(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getX().setY(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getX().setZ(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getY().setX(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getY().setY(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getY().setZ(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getZ().setX(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getZ().setY(0); // record data
            obj.getDirectionInfo().getDirectionYprUncertainty().getZ().setZ(0); // record data
            obj.getDirectionInfo().setYaw(fusion_data_ptr_->m_objects[i].m_orientation.yaw);
            obj.getDirectionInfo().setYawUncertainty(0); // record data
            obj.getDirectionInfo().setYawRate(0); // record data, use "float m_yaw_rate_rps{ 0.0f };" in vehicle sensor if need
            obj.getDirectionInfo().setYawRateUncertainty(0); // record data

            // @14 :BirdViewCorners; [missing]
            // obj.setBvCorners(0);

            // @15 :MotionInfo;
            obj.getMotionInfo().setIsValid(1); // record data
            obj.getMotionInfo().setMotionStatus(0); // record data
            obj.getMotionInfo().getCenter().setX(fusion_data_ptr_->m_objects[i].m_body_position.x);
            obj.getMotionInfo().getCenter().setY(fusion_data_ptr_->m_objects[i].m_body_position.y);
            obj.getMotionInfo().getCenter().setZ(fusion_data_ptr_->m_objects[i].m_body_position.z); // record data
            obj.getMotionInfo().getCenterUncertainty().getX().setX(0);
            obj.getMotionInfo().getCenterUncertainty().getX().setY(0);
            obj.getMotionInfo().getCenterUncertainty().getX().setZ(0); // record data
            obj.getMotionInfo().getCenterUncertainty().getY().setX(0);
            obj.getMotionInfo().getCenterUncertainty().getY().setY(0);
            obj.getMotionInfo().getCenterUncertainty().getY().setZ(0); // record data
            obj.getMotionInfo().getCenterUncertainty().getZ().setX(0); // record data
            obj.getMotionInfo().getCenterUncertainty().getZ().setY(0); // record data
            obj.getMotionInfo().getCenterUncertainty().getZ().setZ(0); // record data

            obj.getMotionInfo().getVelocity().setX(fusion_data_ptr_->m_objects[i].m_absolute_speed * cos(fusion_data_ptr_->m_objects[i].m_orientation.yaw));
            obj.getMotionInfo().getVelocity().setY(fusion_data_ptr_->m_objects[i].m_absolute_speed * sin(fusion_data_ptr_->m_objects[i].m_orientation.yaw));
            obj.getMotionInfo().getVelocity().setZ(0); // record data
            obj.getMotionInfo().getVelocityUncertainty().getX().setX(0);
            obj.getMotionInfo().getVelocityUncertainty().getX().setY(0);
            obj.getMotionInfo().getVelocityUncertainty().getX().setZ(0); // record data
            obj.getMotionInfo().getVelocityUncertainty().getY().setX(0);
            obj.getMotionInfo().getVelocityUncertainty().getY().setY(0);
            obj.getMotionInfo().getVelocityUncertainty().getY().setZ(0); // record data
            obj.getMotionInfo().getVelocityUncertainty().getZ().setX(0); // record data
            obj.getMotionInfo().getVelocityUncertainty().getZ().setY(0); // record data
            obj.getMotionInfo().getVelocityUncertainty().getZ().setZ(0); // record data
            obj.getMotionInfo().getAcceleration().setX(fusion_data_ptr_->m_objects[i].m_relative_acceleration.x);
            obj.getMotionInfo().getAcceleration().setY(fusion_data_ptr_->m_objects[i].m_relative_acceleration.y);
            obj.getMotionInfo().getAcceleration().setZ(0); // record data
            obj.getMotionInfo().getAccelerationUncertainty().getX().setX(0);
            obj.getMotionInfo().getAccelerationUncertainty().getX().setY(0);
            obj.getMotionInfo().getAccelerationUncertainty().getX().setZ(0); // record data
            obj.getMotionInfo().getAccelerationUncertainty().getY().setX(0);
            obj.getMotionInfo().getAccelerationUncertainty().getY().setY(0);
            obj.getMotionInfo().getAccelerationUncertainty().getY().setZ(0); // record data
            obj.getMotionInfo().getAccelerationUncertainty().getZ().setX(0); // record data
            obj.getMotionInfo().getAccelerationUncertainty().getZ().setY(0); // record data
            obj.getMotionInfo().getAccelerationUncertainty().getZ().setZ(0); // record data
            obj.getMotionInfo().getJerk().setX(0); // record data
            obj.getMotionInfo().getJerk().setY(0); // record data
            obj.getMotionInfo().getJerk().setZ(0); // record data
            obj.getMotionInfo().getJerkUncertainty().getX().setX(0);
            obj.getMotionInfo().getJerkUncertainty().getX().setY(0);
            obj.getMotionInfo().getJerkUncertainty().getX().setZ(0); // record data
            obj.getMotionInfo().getJerkUncertainty().getY().setX(0);
            obj.getMotionInfo().getJerkUncertainty().getY().setY(0);
            obj.getMotionInfo().getJerkUncertainty().getY().setZ(0); // record data
            obj.getMotionInfo().getJerkUncertainty().getZ().setX(0); // record data
            obj.getMotionInfo().getJerkUncertainty().getZ().setY(0); // record data
            obj.getMotionInfo().getJerkUncertainty().getZ().setZ(0); // record data
            obj.getMotionInfo().setVelocityHeading(0); // record data
            obj.getMotionInfo().setVelocityHeadingUncertainty(0); // record data
            obj.getMotionInfo().setVelocityHeadingRate(0); // record data
            obj.getMotionInfo().setVelocityHeadingRateUncertainty(0); // record data
            obj.getMotionInfo().getRelativeVelocity().setX(fusion_data_ptr_->m_objects[i].m_relative_speed_lon);
            obj.getMotionInfo().getRelativeVelocity().setY(fusion_data_ptr_->m_objects[i].m_relative_speed_lat);
            obj.getMotionInfo().getRelativeVelocity().setZ(0);

            //  @16 motionStatus:Int16;
            obj.setMotionStatus(3); // record data
            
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
            obj.setMaintenanceStatus(4); // record data

            // occlusionStatus @23 :Int16;
            obj.setOcclusionStatus(1); // record data

            // sensorSource @24 :Int16;
            obj.setSensorSource(-1); // record data

            // generalMergeInfo @25 :GeneralMergeInfo;
            obj.getGeneralMergeInfo().setIsValid(1); // record data
            obj.getGeneralMergeInfo().setMergeState(-1); // record data
            obj.getGeneralMergeInfo().setMergeId(184467440); // record data
            obj.getGeneralMergeInfo().setSplitId(184467440); // record data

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
            obj.setDerivedtype(::senseAD::msg::perception::Object::DerivedType::FUSION_OBJECT);// record data

            // attribute @30 :BaseCameraAttribute; [missing]
            // obj.set
            
            // automobileLightStatus @31 :AutomobileLightStatus;  
            obj.getAutomobileLightStatus().setLeftTurn(-1); // record data
            obj.getAutomobileLightStatus().setRightTurn(-1); // record data
            obj.getAutomobileLightStatus().setHazard(-1); // record data
            obj.getAutomobileLightStatus().setBrake(-1); // record data
            obj.getAutomobileLightStatus().setLeftTurnConfidence(0); // record data
            obj.getAutomobileLightStatus().setRightTurnConfidence(0); // record data
            obj.getAutomobileLightStatus().setHazardConfidence(0); // record data
            obj.getAutomobileLightStatus().setBrakeConfidence(0); // record data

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
            obj.setPhone(1); // record data
            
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
            obj.initMatchedSensorObjectInfo(0);

            // colorLabel @55 :UInt16; [0]
            obj.setColorLabel(0); // record data

            // automobileDoorStatus @56 :AutomobileDoorStatus;
            obj.getAutomobileDoorStatus().setBboxValidity(-2); // record data
            obj.getAutomobileDoorStatus().setLeftDoorStatus(-2); // record data
            obj.getAutomobileDoorStatus().setRightDoorStatus(-2); // record data
            obj.getAutomobileDoorStatus().setRearDoorStatus(-2); // record data

            // histInfo @57 :List(Header.HistInfo);
            obj.initHistInfo(0);

            // trackStatus @58 :UInt8; [2 or 3]
            obj.setTrackStatus(2); // record data

            // sensorIdBox @59 :List(Internal2DBBox); [missing]
            // obj.setSensorIdBox(0);

            // motionState @60 :Int8;  [?0]
            obj.setMotionState(0); // record data

            // carDoorState  @61 :Int8; [0]
            obj.setCarDoorState(0); // record data

        }
    }

    fusion_pub_->Pub(std::move(fusion_msg));

    count_++;
    return true;
}


}  // namespace components
}  // namespace hil
