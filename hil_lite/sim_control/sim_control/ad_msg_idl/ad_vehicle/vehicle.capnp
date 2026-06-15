@0xe4d63f14f995d7df;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("senseAD::msg::vehicle");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";


struct TimestampHist {
    # the time when odomstate_info topic was received
    odoTime @0 :UInt64;
     
    # the time when veh_report topic was received
    vehReportTime @1 :UInt64;
    
    # the time when trajectory topic was received
    trajectoryTime @2 :UInt64;
    
    # the time when system_state topic was received
    systemStateTime @3 :UInt64;
}


struct LongStopDriveOff {
    # Main ADC LongitudinalControl requires driving off,  0x1 for request, 0x0 for no request
    longCtrlDriveOff @0 :Bool;
    
    # Longitudinal Control requires deceleration to stop, 0x1 for request, 0x0 for no request
    longCtrlDecToStopReq @1 :Bool;
}

struct PlanningState {
    # dash board display requires 
    vehicleState @0 :UInt32;
    
    # dash board display requires 
    selectedSpeed @1 :UInt32;
}

struct Beam {
    # Brake
    stopLamp @0 :Bool;

    # Turn signal
    turnLeftLamp @1 :Bool;
    turnRightLamp @2 :Bool;

    # Misc
    reservedLamp @3 :List(Bool);
}

struct BrakeCmd {
    # Brake command
    command @0 :Float32;
    enum CmdType {
        cmdNone @0;
        cmdPedal @1;   # Unitless, mapping to pedal raw
        cmdPercent @2; # Percent of maximum torque, range 0 to 1
        cmdTorque @3;  # Nm
        cmdDecel @4;   # m/s^2
    }
    commandType @1 :CmdType;
    ignore @2 :Bool;

    # Parking Brake (0:release 1:lock)
    parkingBrake @3 :UInt32;
}

struct BrakeReport {
    # Brake pedal raw
    pedalInput @0 :Float32;
    pedalCommand @1 :Float32;
    pedalActual @2 :Float32;

    # Brake percent (0-1)
    percentCommand @3 :Float32;
    percentActual @4 :Float32;

    # Brake torque (Nm)
    torqueInput @5 :Float32;
    torqueCommand @6 :Float32;
    torqueActual @7 :Float32;

    # Brake decel (m/s^2)
    decelCommand @8 :Float32;
    decelActual @9 :Float32;

    # Wheel torques from sensor (Nm)
    sensorBrakeTorque @10 :Float32;
    sensorWheelTorque @11 :Float32;

    # Parking Brake (0:release 1:lock)
    parkingBrakeActual @12 :Bool;

    # Status
    busFault @13 :Bool;

    decelCommandValidity @14 :Bool;
    decelActualValidity @15 :Bool;
    remotePackingResp @16 :UInt8;
    assistBrakingStatus @17 :UInt8;

    accBrkngReqDenied @18 :Bool;
}

struct Chassis {
    # Vehicle Speed (m/s)
    vehicleMps @0 :Float32;

    # Wheel Speed (m/s)
    wheelSpeedFl @1 :Float32;
    wheelSpeedFr @2 :Float32;
    wheelSpeedRl @3 :Float32;
    wheelSpeedRr @4 :Float32;

    # Encoder (Wheel Pulse)
    wheelPulseFl @5 :Int32;
    wheelPulseFr @6 :Int32;
    wheelPulseRl @7 :Int32;
    wheelPulseRr @8 :Int32;

    # Real tire pressure (kPa)
    tirePressureFl @9 :Float32;
    tirePressureFr @10 :Float32;
    tirePressureRl @11 :Float32;
    tirePressureRr @12 :Float32;

    # Real suspension height (mm)
    suspensionFl @13 :Float32;
    suspensionFr @14 :Float32;
    suspensionRl @15 :Float32;
    suspensionRr @16 :Float32;

    # Real fuel level in percentage (0-100)
    fuelLevel @17 :Float32;

    # Wheel pulse
    wheelSpeedFlD @18 :UInt16;
    wheelSpeedFrD @19 :UInt16;
    wheelSpeedRlD @20 :UInt16;
    wheelSpeedRrD @21 :UInt16;

    #Wheel Angular Velocity
    frontWheelLav @22 :Float32;
    frontWheelRav @23 :Float32;
    rearWheelLav @24 :Float32;
    rearWheelRav @25 :Float32;

    #Hood Status 
    hoodStatus @26 :UInt8;

    sysPwrMode @27 :UInt8;

    passengerSeatbelt  @28 :Bool;
    driverSeatbelt  @29:Bool;
}

enum GearCommand {
    gearNone @0;
    gearPark @1;
    gearReverse @2;
    gearNeutral @3;
    gearDrive @4;
    gearLow @5;
}

struct GearCmd {
    command @0 :GearCommand;
}

struct ApaCmd {
    # 0X190
    parkStopDist @0 : UInt16;
    parkMaxVel @1 : Float32;
}


struct GearReport {
    # Gear mode
    command @0 :GearCommand;
    actual @1 :GearCommand;

    # Status
    busFault @2 :Bool;
}

struct Imu {
    # Vheicle orginal 3-axis Accel (m/s^2)
    accelX @0 :Float32;
    accelY @1 :Float32;
    accelZ @2 :Float32;

    # Vheicle orginal 3-axis Gyro (rad/s)
    gyroX @3 :Float32;
    gyroY @4 :Float32;
    gyroZ @5 :Float32;

    # GL8 acc Accel (m/s^2)
    accAccelX @6 :Float32;
}

struct Misc {
    # Door
    doorFl @0 :Bool;
    doorFr @1 :Bool;
    doorRl @2 :Bool;
    doorRr @3 :Bool;
    doorHood @4 :Bool;
    doorTrunk @5 :Bool;

    # Button
    btnAccOnoff @6 :Bool;
    btnAccCancel @7 :Bool;
    btnAccResume @8 :Bool;
    btnAccSet @9 :Bool;
    btnAccDisPls @10 :Bool;
    btnAccDisMns @11 :Bool;
    btnAccLkaen  @12 :Bool;
    btnApa  @13 :Bool;
    btnAccReady  @14  :Bool;


    # Reserved
    reserved @15 :List(Bool);


}


struct ModeCmd {
    enum Gl8Mode {
        none @0;
        apa @1;
        acc @2;
    }
    # Master switch, enable all vehicle domain
    enable @0 :Bool;
    motionMode @1 :UInt32;
    controlMode @2 :Gl8Mode;
}

enum MotionMode {
    ackermannMode @0;
    skewMode @1;
    spinMode @2;
    lateralMode @3;
    none @4;
}

struct ModeReport {
    # Exit automode will set to false, such as driver override, system fault,
    # etc.
    enable @0 :Bool;

    # Domain status
    throttleEnable @1 :Bool;
    brakeEnable @2 :Bool;
    steeringEnable @3 :Bool;
    gearEnable @4 :Bool;

    # motion mode
    motionMode @5 :MotionMode;
}

struct Navi {
    # Vheicle orginal GPS WGS84
    latitude @0 :Float64;
    longitude @1 :Float64;
    altitude @2 :Float64;

    # NMEA
    nmeaGga @3 :Text;
}

struct Sonar {
    # Sonar (m)
    array @0 :List(Float32);
}

struct SteeringCmd {
    enum CmdType {
        cmdNone @0;
        cmdAngle @1; # clockwise means negative
        cmdTorque @2;
    }
    # Steering commands
    command @0 :Float32;
    commandType @1 :CmdType;

    velocity @2 :Float32; # deg/s
}

struct SteeringReport {
    # Steering angle (deg)
    angleCommand @0 :Float32;
    angleActual @1 :Float32;

    # Steering torque (Nm)
    torqueCommand @2 :Float32;
    torqueActual @3 :Float32;

    # Status
    busFault @4 :Bool;

    # angle rot
    angleRotspd @5 :UInt32;

    enum ManInterveneFlag {
        manInterveneTrue @0;
        manInterveneFalse @1;
    }
    #man intervene flag
    manIntervene @6 :ManInterveneFlag;
    accEps @7:UInt8;
}

struct ThrottleCmd {
    enum CmdType {
        cmdNone @0;
        cmdPedal @1;         # Unitless, mapping to pedal raw
        cmdPercent @2;       # Percent of maximum throttle, range 0 to 1
        cmdSpeed @3;         # m/s
        cmdSpeedLateral @4;  # m/s lateral speed
        cmdTorque @5;        # Nm
    }
    # Throttle command
    command @0 :Float32;
    commandType @1 :CmdType;
    ignore @2 :Bool;
}

struct ThrottleReport {
    # Throttle pedal raw
    pedalInput @0 :Float32;
    pedalCommand @1 :Float32;
    pedalActual @2 :Float32;

    # Throttle percent (0-1)
    percentCommand @3 :Float32;
    percentActual @4 :Float32;

    # Engine (rpm)
    engineRpm @5 :Float32;

    # Status
    busFault @6 :Bool;

    # GL8
    accEcm  @7 :UInt8;
    torqueCommand @8 :Float32;
    torqueActual @9 :Float32;
}

struct AccCmd {
     enum CmdType { 
         cmdNone @0;
         cmdMs2 @1;
         cmdPercent @2; 
     }
    #accelerate command, maximum=5, minimum=-7
    commandValue @0 :Float32;
    #comand type
    commandType @1 :CmdType;
}

struct AccReport {
    #vehicle actual acc control state
    enum ActualState {
        stateActualIn @0;
        stateActualNo @1;
    }
    stateActual @0 :ActualState;
    #vehicle actual accelerate value, minimum=-7 m/s2, maximum=5 m/s2
    valueActual @1 :Float32;

    #vehicle actual accelerate pedal position, minimum = 0%, maximum = 100%
    pedalPosition @2 :Float32;
    enum ManInterveneFlag {
        manInterveneTrue @0;
        manInterveneFalse @1;
    }
    #man intervene flag
    manIntervene @3 :ManInterveneFlag;
}

struct EpbCmd {
    enum EpbReleasedCmd {
        epbCmdReleased @0;
        epbCmdNotReleased @1;
    }
    commandValue @0 :EpbReleasedCmd;
}

struct EpbReport {
    enum EpbReleasedState {
        epbStateReleased @0;
        epbStateNotReleased @1;
        epbStateFault @2;
    }
    stateActual @0 :EpbReleasedState;
}
struct VehicleCmd {
    # Header include seq, timestamp(last node pub time), and frame_id(ignored)
    header @0 :StdHeader.Header;

    # Autodrive mode command
    mode @1 :ModeCmd;
    # if 'VehicleReport.enable' report disable, canbus will ignore below

    # Drive-by-wire units
    throttle @2 :ThrottleCmd;
    brake @3 :BrakeCmd;
    steering @4 :SteeringCmd;
    gear @5 :GearCmd;

    # Assist devices
    beam @6 :Beam;

    # time stamp hisoty, to be used for latency time evaluation
    timeStampHist @7 :TimestampHist;

    # to send out the longitudinal cmd for decelerate to stop and driveoff 
    longStopDriveOff @8 :LongStopDriveOff;

    # to send out the vehicleState and selectedSpeed for dash board display 
    planningState @9 :PlanningState;    
    acc @10 :AccCmd;
    epb @11 :EpbCmd;    
    apa @12 :ApaCmd;
}

struct VehicleReport {
    # Header include seq, timestamp, and frame_id(vehicle_type)
    header @0 :StdHeader.Header;

    # Autodrive mode report
    mode @1 :ModeReport;

    # Drive-by-wire units report
    throttle @2 :ThrottleReport;
    brake @3 :BrakeReport;
    steering @4 :SteeringReport;
    gear @5 :GearReport;

    # Assist devices report
    chassis @6 :Chassis;
    beam @7 :Beam;
    imu @8 :Imu;
    navi @9 :Navi;
    sonar @10 :Sonar;
    misc @11 :Misc;
    acc @12 :AccReport;
    epb @13 :EpbReport;
}
