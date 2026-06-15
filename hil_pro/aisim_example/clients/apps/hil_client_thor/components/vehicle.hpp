/*
 * Copyright (C) 2025 SenseTime Group Limited. All rights reserved.
 * Shi hongtao <shihongtao@senseauto.com>
 */

#pragma once

#include <inttypes.h>
#include <mutex>

#include <cmath>
#include <iostream>
#include <algorithm>

#include <vector>

namespace senseAD {
namespace sim_proxy {
namespace data_type {

#pragma pack(push, 1)

struct LongStopDriveOff {
    /**
     * Main ADC LongitudinalControl requires driving off
     *   - 0x1 for request
     *   - 0x0 for no request
     */
    bool longCtrlDriveOff;

    /**
     * Longitudinal Control requires deceleration to stop
     *    - 0x1 for request
     *    - 0x0 for no request
     */
    bool longCtrlDecToStopReq;
};
struct PlanningState {
    // dash board display requires
    uint32_t vehicleState;

    // dash board display requires
    uint32_t selectedSpeed;
};

struct Beam {
    // Brake
    bool stopLamp;

    // Turn signal
    bool turnLeftLamp;
    bool turnRightLamp;
};

struct BrakeCmd {
    enum CmdType {
        CmdNone = 0,
        CmdPedal,    // Unitless, mapping to pedal raw
        CmdPercent,  // Percent of maximum torque, range 0 to 1
        CmdTorque,   // Nm
        CmdDecel,    // m/s^2
    };
    float command;

    CmdType commandType;
    bool ignore;

    /**
     * Parking Brake
     *    0:release
     *    1:lock
     */
    uint8_t parkingBrake;
};

struct BrakeReport {
    // Brake pedal raw
    float pedalInput;
    float pedalCommand;
    float pedalActual;

    // Brake percent (0-1)
    float percentCommand;
    float percentActual;

    // Brake torque (Nm)
    float torqueInput;
    float torqueCommand;
    float torqueActual;

    // Brake decel (m/s^2)
    float decelCommand;
    float decelActual;

    // Wheel torques from sensor (Nm)
    float sensorBrakeTorque;
    float sensorWheelTorque;

    // Parking Brake (0:release 1:lock)
    bool parkingBrakeActual;

    // Status
    bool busFault;

    bool decelCommandValidity;
    bool decelActualValidity;

    uint8_t remotePackingResp;
    uint8_t assistBrakingStatus;

    bool accBrkngReqDenied;
};

struct Chassis {
    // Vehicle Speed (m/s)
    float vehicleMps;

    // Wheel Speed (m/s)
    float wheelSpeedFl;
    float wheelSpeedFr;
    float wheelSpeedRl;
    float wheelSpeedRr;

    // Encoder (Wheel Pulse)
    int32_t wheelPulseFl;
    int32_t wheelPulseFr;
    int32_t wheelPulseRl;
    int32_t wheelPulseRr;

    // Real tire pressure (kPa)
    float tirePressureFl;
    float tirePressureFr;
    float tirePressureRl;
    float tirePressureRr;

    // Real suspension height (mm)
    float suspensionFl;
    float suspensionFr;
    float suspensionRl;
    float suspensionRr;

    // Real fuel level in percentage (0-100)
    float fuelLevel;

    // Wheel pulse
    uint16_t wheelSpeedFlD;
    uint16_t wheelSpeedFrD;
    uint16_t wheelSpeedRlD;
    uint16_t wheelSpeedRrD;

    // Wheel Angular Velocity
    float frontWheelLav;
    float frontWheelRav;
    float rearWheelLav;
    float rearWheelRav;

    // Hood Status
    uint8_t hoodStatus;

    uint8_t sysPwrMode;

    bool passengerSeatbelt;
    bool driverSeatbelt;
    bool standStill;

    float yawRate;
};

enum GearCommand {
    GearNone,
    GearPark,
    GearReverse,
    GearNeutral,
    GearDrive,
    GearLow,
};
struct GearCmd {
    GearCommand command;
};

struct ApaCmd {
    // 0X190
    uint16_t parkStopDist;
    float parkMaxVel;
};

struct GearReport {
    // Gear mode
    GearCommand command;
    GearCommand actual;

    // Status
    bool busFault;

    // man intervene flag
    bool manIntervene;
};

struct Imu {
    // Vheicle orginal 3-axis Accel (m/s^2)
    float accelX;
    float accelY;
    float accelZ;

    // Vheicle orginal 3-axis Gyro (rad/s)
    float gyroX;
    float gyroY;
    float gyroZ;

    // GL8 acc Accel (m/s^2)
    float accAccelX;
};

struct Misc {
    // Door
    bool doorFl;
    bool doorFr;
    bool doorRl;
    bool doorRr;
    bool doorHood;
    bool doorTrunk;

    // Button
    bool btnAccOnoff;
    bool btnAccCancel;
    bool btnAccResume;
    bool btnAccSet;
    bool btnAccDisPls;
    bool btnAccDisMns;
    bool btnAccLkaen;
    bool btnApa;
    bool btnAccReady;

    uint8_t driverSeatBeltst;
    uint8_t leftMirrorFoldUnfoldSt;
    uint8_t rightMirrorFoldUnfoldSt;
};

struct ModeCmd {
    enum Gl8Mode { None = 0, APA, ACC };

    bool enable;
    uint32_t motionMode;
    Gl8Mode controlMode;

    uint32_t HadSt;
    uint32_t state1;
    uint32_t state2;
    uint32_t state3;
    float reserved1;
    float reserved2;
    float reserved3;
};

enum MotionMode { ackermannMode = 0, skewMode, spinMode, lateralMode, none };

struct ModeReport {
    // Exit automode will set to false, such as driver override, system fault,
    // etc.
    bool enable;

    // Domain status
    bool throttleEnable;
    bool brakeEnable;
    bool steeringEnable;
    bool gearEnable;

    // motion mode
    MotionMode motionMode;
};

struct Navi {
    // Vheicle orginal GPS WGS84
    double latitude;
    double longitude;
    double altitude;

    // NMEA
    // nmeaGga @3 :Text;
};

struct Sonar {
    // Sonar (m)
    // array @0 :List(Float32);
};

struct SteeringCmd {
    enum CmdType {
        CmdNone = 0,
        CmdAngle,  // clockwise means negative
        CmdTorque
    };
    float command;
    CmdType commandType;

    float velocity;  // deg/s
};

struct SteeringReport {
    // Steering angle (deg)
    float angleCommand;
    float angleActual;

    // Steering torque (Nm)
    float torqueCommand;
    float torqueActual;

    // Status
    bool busFault;

    // angle rot
    uint32_t angleRotspd;

    enum ManInterveneFlag { manInterveneTrue = 0, manInterveneFalse };
    // man intervene flag
    ManInterveneFlag manIntervene;
    uint8_t accEps;
    uint32_t manInterveneTorque;
};

struct ThrottleCmd {
    enum CmdType {
        CmdNone = 0,
        CmdPedal,         // Unitless, mapping to pedal raw
        CmdPercent,       // Percent of maximum throttle, range 0 to 1
        CmdSpeed,         // m/s
        CmdSpeedLateral,  // m/s lateral speed
        CmdTorque         // Nm
    };

    float command;
    CmdType commandType;
    bool ignore = false;
};

struct ThrottleReport {
    // Throttle pedal raw
    float pedalInput;
    float pedalCommand;
    float pedalActual;

    // Throttle percent (0-1)
    float percentCommand;
    float percentActual;

    // Engine (rpm)
    float engineRpm;

    // Status
    bool busFault;

    // GL8
    uint8_t accEcm;
    float torqueCommand;
    float torqueActual;

    // override
    bool accDriverOrvd;
};

struct AccCmd {
    enum CmdType { cmdNone = 0, cmdMs2, cmdPercent };

    // accelerate command, maximum=5, minimum=-7
    float commandValue;
    CmdType commandType;
};

struct AccReport {
    // vehicle actual acc control state
    enum ActualState { stateActualIn = 0, stateActualNo };
    ActualState stateActual;
    // vehicle actual accelerate value, minimum=-7 m/s2, maximum=5 m/s2
    float valueActual;

    // vehicle actual accelerate pedal position, minimum = 0%, maximum = 100%
    float pedalPosition;
    enum ManInterveneFlag { manInterveneTrue = 0, manInterveneFalse };
    // man intervene flag
    ManInterveneFlag manIntervene;
};

struct EpbCmd {
    enum EpbReleasedCmd { epbCmdReleased = 0, epbCmdNotReleased };
    EpbReleasedCmd commandValue;
};

struct EpbReport {
    enum EpbReleasedState {
        epbStateReleased = 0,
        epbStateNotReleased,
        epbStateFault
    };
    EpbReleasedState stateActual;
};

struct BodyReport {
    uint64_t stateFlags;
    uint32_t sunshineIntensity;
    uint32_t lightSignal;
};

struct VehicleCmd {
    // Autodrive mode command
    ModeCmd mode;

    // if 'VehicleReport.enable' report disable, canbus will ignore below
    ThrottleCmd throttle;
    BrakeCmd brake;
    SteeringCmd steering;
    GearCmd gear;

    // Assist devices
    Beam beam;

    // to send out the longitudinal cmd for decelerate to stop and driveoff
    LongStopDriveOff longStopDriveOff;

    // to send out the vehicleState and selectedSpeed for dash board display
    PlanningState planningState;

    AccCmd acc;
    EpbCmd epb;
    ApaCmd apa;
};

struct VehicleReport {
    ModeReport mode;

    ThrottleReport throttle;
    BrakeReport brake;
    SteeringReport steering;
    GearReport gear;

    // Assist devices report
    Chassis chassis;
    Beam beam;
    Imu imu;
    Navi navi;
    // Sonar sonar;
    Misc misc;
    AccReport acc;
    EpbReport epb;

    // Vehicle body report
    BodyReport body;
};

template <typename T>
struct UdpMsg {
    uint8_t header;
    uint8_t version;
    uint8_t reserved[2];
    uint16_t msg_id;
    uint16_t size;
    uint32_t seq;
    uint64_t timestamp_ns;
    T data;
};

/*
包头定义：
1.VehicleReport
    header: 0xee
    version: 0x01
    msg_id: 0x01
2.VehicleCmd
    header: 0xee
    version: 0x01
    msg_id: 0x02


使用小端序，不做字节对齐
*/

#pragma pack(pop)

}  // namespace data_type
}  // namespace sim_proxy
}  // namespace senseAD



class VehicleControlState {
public:
    // === throttle ===
    void SetThrottle(double throttle_ad, double throttle_ad_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        throttle_ad_ = throttle_ad;
        throttle_ad_type_ = throttle_ad_type;
    }

    void SetDriverThrottle(double throttle_driver, double throttle_driver_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        throttle_driver_ = throttle_driver;
        throttle_driver_type_ = throttle_driver_type;
    }

    std::pair<double, double> GetThrottle() const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (statemachine_ == 0 || statemachine_ == 5)  { return { throttle_driver_, throttle_driver_type_ }; }
        else { return { throttle_ad_, throttle_ad_type_ }; }
    }

    // === brake ===
    void SetBrake(double brake_ad, double brake_ad_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        brake_ad_ = brake_ad;
        brake_ad_type_ = brake_ad_type;
    }

    void SetDriverBrake(double brake_driver, double brake_driver_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        brake_driver_ = brake_driver;
        brake_driver_type_ = brake_driver_type;
    }

    std::pair<double, double> GetBrake() const {
        std::lock_guard<std::mutex> lock(mutex_);
        // std::cout << "brake_ad_type_=" << brake_ad_type_ << "  brake_driver_type_=" << brake_driver_type_ << std::endl;
        if (brake_ad_type_ == 2 ) { return { brake_ad_, brake_ad_type_ }; }
        else if (statemachine_ == 0 || statemachine_ == 5) { return { brake_driver_, brake_driver_type_ }; }
        else { return { brake_ad_, brake_ad_type_ }; }
    }

    // === steering ===
    void SetSteering(double steering_ad, double steering_ad_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        steering_ad_ = SteeringWheelToWheelAngle(steering_ad);
        steering_ad_type_ = steering_ad_type;
    }

    void SetDriverSteering(double steering_driver) {
        std::lock_guard<std::mutex> lock(mutex_);
        steering_driver_ = steering_driver;
        // steering_ad_type_ = 0;
    }

    std::pair<double, double> GetSteering() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "steering_control_mode="<< steering_ad_type_<< "  steering_driver_="<< steering_driver_<< "  steering_ad_="<< steering_ad_<<std::endl;
        // steering_ad_type_: 0$none, 1$panellight, 2$hadcontrol, 3$panelheavy
        // if (statemachine_ == 0 || statemachine_ == 1 || statemachine_ == 2 ) { return { steering_driver_, 0 }; }
        // else { return { steering_ad_, steering_ad_type_ }; }
        if (steering_ad_type_ > 0) { return { steering_ad_, steering_ad_type_ }; }
        else { return { steering_driver_, steering_ad_type_ }; }
    }

    double SteeringWheelToWheelAngle(double angle, double ratio = 1.0, double max_angle = 360.0) {
        // 轮端角 = 方向盘角 / 转向传动比
        double wheel_angle = angle / ratio;
        // 限幅
        wheel_angle = std::clamp(wheel_angle, -max_angle, max_angle);
        return wheel_angle;
    }

    // === statemachine ===
    void SetStatemachie(uint32_t statemachine_ad) {
        std::lock_guard<std::mutex> lock(mutex_);
        statemachine_ = statemachine_ad;
    }

    struct LaneInfo {
        double left_distance = 99.9;
        double right_distance = 99.9;
        std::vector<double> left_poly_coeffs;
        std::vector<double> right_poly_coeffs;
    };

    void SetLaneDistance(double left_lane_distance,
                         double right_lane_distance,
                         const std::vector<double>& left_poly_coeffs,
                         const std::vector<double>& right_poly_coeffs) {
        std::lock_guard<std::mutex> lock(mutex_);
        perception_lane_info_.left_distance = left_lane_distance;
        perception_lane_info_.right_distance = right_lane_distance;
        perception_lane_info_.left_poly_coeffs = left_poly_coeffs;
        perception_lane_info_.right_poly_coeffs = right_poly_coeffs;
    }

    // 获取车道信息
    LaneInfo GetLaneInfo() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return perception_lane_info_;
    }

    void SetCurvature(double cur) {
        std::lock_guard<std::mutex> lock(mutex_);
        curvature_est_ = cur;
    }

    double GetCurvature() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return curvature_est_;
    }

    void SetSpd(double spd) {
        std::lock_guard<std::mutex> lock(mutex_);
        spd_ = spd;
    }

    double GetSpd() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return spd_;
    }    

    void SetCruiseSpd(double cruise_spd) {
        std::lock_guard<std::mutex> lock(mutex_);
        cruise_spd_ = cruise_spd;
    }

    double GetCruiseSpd() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return cruise_spd_;
    }

private:
    mutable std::mutex mutex_;
    uint32_t statemachine_ = 0;

    double throttle_ad_ = 0.0;
    double throttle_ad_type_ = 0.0;
    double throttle_driver_ = 0.0;
    double throttle_driver_type_ = 0.0;
    
    double brake_ad_ = 0.0;
    double brake_ad_type_ = 0.0;
    double brake_driver_ = 0.0;
    double brake_driver_type_ = 0.0;

    double steering_ad_ = 0.0;
    double steering_ad_type_ = 0.0;

    double steering_driver_ = 0.0;

    LaneInfo perception_lane_info_;

    double curvature_est_ = 0.0;
    double cruise_spd_ = -1.0;
    double spd_ = 0.0;
};
