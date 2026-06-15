@0x8e2085ba631b1e83;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("senseAD::msg::planning");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct NopHmiLcInfo {
    enum LcType {
        lcTypeNone @0;
        lcTypeILC @1;
        lcTypeMLC @2;
        lcTypeALC @3;
    }
    lcType @0 :LcType;

    enum MlcType {
        mlcTypeNone @0;
        mlcTypeRoadToRamp @1;
        mlcTypeRampToRoad @2;
        mlcTypeRoadToRoad @3;
        mlcTypeRampToRamp @4;
    }
    mlcType @1 :MlcType;

    enum LcStage {
        lcStageNone @0;
        lcStageWait @1;
        lcStageProcess @2;
        lcStageBack @3;
        lcStageDone @4;
    }
    lcStage @2 :LcStage;

    enum LcDirection {
        lcDirectionNone @0;
        lcDirectionLeft @1;
        lcDirectionRight @2;
    }
    lcDirection @3 :LcDirection;

    targetLaneId @4 :UInt64;
}

struct NopHmiCipvInfo {
    hasCipv @0 :Bool;
    trackId @1 :Int32;
}

struct NopHmiRoadInfo {
    velLimit @0 :Float32;
}

struct NopHmiDodgeInfo {
    truckId @0 :List(Int32);
    objectId @1 :List(Int32);
}

struct VelHmiInfo {
    selectedTimeHeadway @0 :Int32;
    selectedSpeed @1 :UInt32;
    vehicleState @2 :Int32;
}

struct NopHmiPanelInfo {
    # Header include seq, timestamp(last node pub time), and frame_id
    header @0 :StdHeader.Header;

    lcInfo @1 :NopHmiLcInfo;
    cipvInfo @2 :NopHmiCipvInfo;
    roadInfo @3 :NopHmiRoadInfo;
    dodgeInfo @4 :NopHmiDodgeInfo;
    vehicleInfo @5 :VelHmiInfo;
}