@0xe63d68e99c2b73b3;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("chery::rscl::vehicle_state");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct VehicleState {
    header @0 : StdHeader.Header;
    steerAngle @1 : Float32;
    steerAngleSpeed @2 : Float32;
    brakePedalPressed @3 : Bool;
    brakeCylinderPressure @4 : Float32;
    brakeRodStroke @5 : Float32;
    wheelBrakeForce @6 : Float32;
    accelerationPedalPosition @7 : Float32;
    accelerationPedalOverride @8 : Bool;
    vehicleSpeed @9 : Float32;
    longitudinalAcceleration @10 : Float32;
    lateralAcceleration @11 : Float32;
    yawRate @12 : Float32;
    imuAccelerationX @13 : Float32;
    imuAccelerationY @14 : Float32;
    imuAccelerationZ @15 : Float32;
    wheelSpeedFrontLeft @16 : Float32;
    wheelSpeedFrontRight @17 : Float32;
    wheelSpeedRearLeft @18 : Float32;
    wheelSpeedRearRight @19 : Float32;
    enum DriveDirection {
      wheelDirInit @0;
      wheelDirForward @1;
      wheelDirBackward @2;
      wheelDirStop @3;
      wheelDirInvalid @4;
      wheelDirReserved @5;
    }
    wheelRotationDirectionFrontLeft @20 : DriveDirection;
    wheelRotationDirectionFrontRight @21 : DriveDirection;
    wheelRotationDirectionRearLeft @22 : DriveDirection;
    wheelRotationDirectionRearRight @23 : DriveDirection;
    enum TurnLightStatus {
      lightOff @0;
      lightLeft @1;
      lightRight @2;
    }
    turnLightStatus @24 : TurnLightStatus;
    autoHoldStatus @25 : Int32;
    scmActive @26 : Bool;
    scmAvailable @27 : Bool;
    dtcIntervention @28 : Bool;
    dtcAvailable @29 : Bool;
    dtcActive @30 : Bool;
    noBrakeForce @31 : Bool;
    hhcFailStatus @32 : Bool;
    hhcActive @33 : Bool;
    switchOffCruiseControl @34 : Bool;
    aebActive @35 : Bool;
    aebAvailable @36 : Bool;
    cdpActive @37 : Bool;
    cdpFailStatus @38 : Bool;
    ebdFailStatus @39 : Bool;
    accelerationPedalPositionValid @40 : Bool;
    yasCalibrated @41 : Bool;
    driverPedalPressure @42 : Float32;
    driverPedalPressureValid @43 : Bool;
    abpActive @44 : Bool;
    abpAvailable @45 :Bool;
    awbActive @46 : Bool;
    awbAvailable @47 : Bool;
    abaActive @48 : Bool;
    abaAvailable @49 : Bool;
    abaLevel @50 : Int32;
    frontLeftSeatOccupied @51 : Bool;
    frontLeftSeatBeltFaultStatus @52 : Bool;
    powerMode @53 : Int32;
}
