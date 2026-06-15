@0xa440f867f96c09ee;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("senseAD::msg::tap");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

# topic is: "/tap/as_core_out"

struct ASTapObject {
    trackId @0 :UInt8;
    status @1 :UInt8;
    age @2 :UInt16;
    visTrackId @3 :UInt16;
    fusTrkId @4 :UInt16;
    vcsLongPosn @5 :Float32;
    vcsLatPosn @6 :Float32;
    vcsHeading @7 :Float32;
    vcsLatPosnCoG @8 :Float32;
    vcsLongPosnCoG @9 :Float32;
    speed @10 :Float32;
    headingRate @11 :Float32;
    vcsLatVel @12 :Float32;
    vcsLongVel @13 :Float32;
    vcsLongVelModified @14 :Float32;
    vcsLatAccel @15 :Float32;
    vcsLongAccel @16 :Float32;
    pathDisNear @17 :Float32;
    pathDisFar @18 :Float32;
    ttiFront @19 :Float32;
    ttiRear @20 :Float32;
    ttpFront @21 :Float32;
    ttpRear @22 :Float32;
    collisionAssessment @23 :Float32;
    ttc @24 :Float32;
    lane @25 :Float32;
    trackLaneConf @26 :Float32;
    trackLength @27 :Float32;
    trackWidth @28 :Float32;
    objectClass @29 :Int32;
    detectionSensor @30 :Int32;
    probDet @31 :Float32;
    stageAge @32 :Int16;
    movement @33 :UInt8;
    positionConfidence @34 :UInt8;
    cmbbPrimaryConfidence @35 :UInt8;
    fcwConfidence @36 :UInt8;
    goeConfirmedStatus @37 :UInt8;
    visLongPos @38 :Float32;
    visLatPos @39 :Float32;
    visLongVel @40 :Float32;
    visLatVel @41 :Float32;
    visLatAccel @42 :Float32;
    visLongAccel @43 :Float32;
    visTtc @44 :Float32;
    visStatus @45 :UInt8;
    visAge @46 :UInt8;
    visStreamCnt @47 :UInt8;
    fusStreamCnt @48 :UInt8;
    numOfNearTarget @49 :UInt8;
    fObjObstruct @50 :UInt8;
    fObjBeyondGuardrail @51 :UInt8;
    fObjBeyondRoadedge  @52 :UInt8;
    ncapscene @53 :UInt8;
}

struct ASTapOut {
    tselTapVeh @0 :ASTapObject;
    tselTapVru @1 :ASTapObject;
    vehTargetCnt @2 :UInt8;
    vruTargetCnt @3 :UInt8;
    tapRlc @4 :UInt8;
    tapMajorVer @5 :UInt8;
    tapMinorVer @6 :UInt8;
}

struct ASVseIpcHeader {
    vseVersionMajor @0 :UInt8;
    vseVersionMinor @1 :UInt8;
    startTimestampMs @2 :UInt32;
    startTimestampUsHigh @3 :UInt32;
    startTimestampUsLow @4 :UInt32;
    endTimestampMs @5 :UInt32;
    endTimestampUsHigh @6 :UInt32;
    endTimestampUsLow @7 :UInt32;
}

struct ASHoststateIpcSeries {
    timestampMs @0 :List(UInt32);
    ywarateRps @1 :List(Float32);
    speedMps @2 :List(Float32);
    slipRad @3 :List(Float32);
    rearPositionLongM @4 :List(Float32);
    rearPositionLatM @5 :List(Float32);
    headingRad @6 :List(Float32);
    pitchRad @7 :List(Float32);
    rollRad @8 :List(Float32);
}
struct ASVseIpc {
    vseHeader @0 :ASVseIpcHeader;
    rearAxleStateSeries @1 :ASHoststateIpcSeries;
    hostLength @2 :Float32;
    hostWidth @3 :Float32;
    hostTurnindicator @4 :UInt8;
    fReverseStatus @5 :UInt8;
    time @6 :Float32;
    hostSpeed @7 :Float32;
    hostSpeedUnfiltered @8 :Float32;
    hostSpeedEstimationMps @9 :Float32;
    hostYawrate @10 :Float32;
    hostYawrateUnfilteredRps @11 :Float32;
    hostLongAccel @12 :Float32;
    hostLatAccel @13 :Float32;
    hostPitchRad @14 :Float32;
    hostRollRad @15 :Float32;
    vCSSideslip @16 :Float32;
    vCSLongVel @17 :Float32;
    vCSLatVel @18 :Float32;
    sensorSideslip @19 :Float32;
    sensorLongVel @20 :Float32;
    sensorLatVel @21 :Float32;
    rearCurvature @22 :Float32;
    rearCurvaturerate @23 :Float32;
    rearSideslip @24 :Float32;
    vehIndex @25 :UInt32;
    hostSteeringwheelangle @26 :Float32;
    hostSteeringWheelAngleRate @27 :Float32;
    hostSlopeLongRad @28 :Float32;
    hostSlopeLatRad @29 :Float32;
    wIYawRateTimestampMs @30 :UInt32;
    absActive @31 :UInt8;
}

struct AsCoreOut {
    targetAcrossPath    @0 :ASTapOut;
    vehiclestateestimated   @1 :ASVseIpc;
    activesafetyRollingcnt  @2 :UInt8;
}

struct  AsCoreOutMsg {
   header @0 : StdHeader.Header;
   asCoreOut @1 :AsCoreOut;
}
