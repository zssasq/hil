#include <memory>
#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <messages/localization/localization.pb.h>
#include <aimotive/simulator/sensors/vehicle/interface/vehicle_messages.h>
#include <aimotive/simulator/sensors/gps/interface/gps_messages.h>
#include <aimotive/simulator/sensors/imu/interface/imu_messages.h>
#include "common/base_publisher.h"
#include "common/runtime_context.h"
#include "components/timer_component.h"

namespace hil {
namespace components {

namespace assvi = aim::sim::sensors::vehicle::interface;
namespace assgi = aim::sim::sensors::gps::interface;
namespace assii = aim::sim::sensors::imu::interface;

using MessageType = zark::localization::LocalizationInfo;

struct LLH {
    double lon;
    double lat;
    double height;

    LLH(double x = 0.0, double y = 0.0, double z = 0.0)
        : lon(x), lat(y), height(z) {}
};

struct Point {
    double x;
    double y;
    double z;
    Point(double x = 0.0, double y = 0.0, double z = 0.0) : x(x), y(y), z(z) {}

    Point operator+(const Point& p2) const {
        return {this->x + p2.x, this->y + p2.y, this->z + p2.z};
    }
    Point operator-(const Point& p2) const {
        return {this->x - p2.x, this->y - p2.y, this->z - p2.z};
    }

    double Normal() const { return x * x + y * y + z * z; }
};

struct Rotation {
    float yaw;
    float pitch;
    float roll;
    Rotation(double x = 0.0, double y = 0.0, double z = 0.0)
        : yaw(x), pitch(y), roll(z) {}
};

struct LocalizationSensor {
    Point position_precision    = {9.721179962158203, 22.671783447265625, 0};
    Point orientation_precision = {0, 0, 0};
    Point acceleration          = {0, 0, 0};
    Point misalignment_angle    = {0, 0, 0};
    Point gyro_bias             = {
        -0.000527103547938168, -0.0006108793313615024, 0.000464243465103209};
    Point accel_bias = {0.0010015199659392238, 0.000001519918441772461,
        0.000001519918441772461};
    float cn0        = 43;
    std::array<double, 2> covariance = {0, 1};

    LLH   llh;
    Point velocity_enu;
    Point velocity_vcs;
    Point acceleration_vcs;

    Point    local_pose;
    Rotation local_rotation;

    Rotation global_orientation;

    glm::quat quaternion;

    size_t sequence_num{0};
    size_t local_frame_counter = 1;

    double steer_wheel_offset;
    double yawrate;

    Point    origin_point;
    Rotation origin_rotation{0, 0, 0};
    bool     is_initialized = false;

    LocalizationSensor() {}

    ~LocalizationSensor() {}

    void updateStepInfo(std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr,
        std::shared_ptr<assii::ImuMessage>                     imu_data_ptr,
        std::shared_ptr<assgi::GpsMessage>                     gps_data_ptr);

 private:
    inline void getSequenceNum(
        std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr) {
        // sequence_num = vehicle_data_ptr->m_sequence_number;
        sequence_num++;
    }

    inline void getLLH(std::shared_ptr<assgi::GpsMessage> gps_data_ptr) {
        llh.lat    = gps_data_ptr->m_gcs_coordinates.longitude;
        llh.lon    = gps_data_ptr->m_gcs_coordinates.latitude;
        llh.height = gps_data_ptr->m_gcs_coordinates.altitude;
    }

    //  Sensor's velocity in NED (North-East-Down) frame [m/s] (x - North, y -
    //  East, z - Down). velocity in proto is ENU.
    inline void getVelocityENU(
        std::shared_ptr<assgi::GpsMessage> gps_data_ptr) {
        velocity_enu.x = gps_data_ptr->m_velocity.east;     // east  value
        velocity_enu.y = gps_data_ptr->m_velocity.north;    // north  value
        velocity_enu.z = -(gps_data_ptr->m_velocity.down);  // up  value
    }

    inline void getVelocityVCS(
        std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr) {
        velocity_vcs.x = vehicle_data_ptr->m_ego_motion.m_velocity.x;
        velocity_vcs.y = 0;
        velocity_vcs.z = 0;
    }

    inline void getAccelerationVCS(
        std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr) {
        acceleration_vcs.x = vehicle_data_ptr->m_ego_motion.m_acceleration.x;
        acceleration_vcs.y = 0;
        acceleration_vcs.z = 0;
    }

    inline Point getPoseFromTransform(
        std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr) {
        Point pose_;
        pose_.x = vehicle_data_ptr->m_ego_motion.m_rt_transform.v[12];
        pose_.y = vehicle_data_ptr->m_ego_motion.m_rt_transform.v[13];
        pose_.z = vehicle_data_ptr->m_ego_motion.m_rt_transform.v[14];
        return pose_;
    }

    inline Rotation getRotationNED2ENU(
        std::shared_ptr<assii::ImuMessage> imu_data_ptr) {
        Rotation rotation;
        rotation.yaw =
            aim::sim::api::radians(90 - imu_data_ptr->m_orientation_ned.yaw);
        rotation.pitch =
            aim::sim::api::radians(imu_data_ptr->m_orientation_ned.pitch);
        rotation.roll =
            aim::sim::api::radians(imu_data_ptr->m_orientation_ned.roll);
        return rotation;
    }

    inline Rotation ExtractEulerZYX(const aim::sim::api::float4x4& r) const {
        Rotation rotation;
        float    sy       = glm::sqrt(r[0] * r[0] + r[1] * r[1]);
        bool     singular = sy < 1.0e-6f;
        if (!singular) {
            rotation.roll  = std::atan2(r[6], r[10]);
            rotation.pitch = std::atan2(-r[2], sy);
            rotation.yaw   = std::atan2(r[1], r[0]);
        } else {
            rotation.roll  = std::atan2(-r[9], r[5]);
            rotation.pitch = std::atan2(-r[2], sy);
            rotation.yaw   = 0.f;
        }
        return rotation;
    }

    inline Rotation convertYawToNorthZero(Rotation& rotation) {
        Rotation global_orientation;
        global_orientation.yaw   = aim::sim::api::degrees(rotation.yaw);
        global_orientation.roll  = aim::sim::api::degrees(rotation.roll);
        global_orientation.pitch = aim::sim::api::degrees(rotation.pitch);
        return global_orientation;
    }

    inline void getSteerWheelOffset(
        std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr) {
        steer_wheel_offset = 0;
    }

    inline void getYawRate(
        std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr) {
        yawrate = vehicle_data_ptr->m_vehicle_state.m_yaw_rate_rps;
    }

    void getQuaterniond();
};

struct LocalizationConfig : public TimerComponentConfig {};

class LocalizationComponent : public TimerComponent {
 public:
    LocalizationComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const LocalizationConfig&                                      config)
        : TimerComponent(rt, config) {}

 protected:
    bool OnInit() override;

    bool OnTick(uint64_t nano_ts) override;

 private:
    std::shared_ptr<assvi::VehicleMessage>               vehicle_data_ptr_;
    std::shared_ptr<assii::ImuMessage>                   imu_data_ptr_;
    std::shared_ptr<assgi::GpsMessage>                   gps_data_ptr_;
    LocalizationSensor                                   local_sensor_;
    std::shared_ptr<hil::common::Publisher<MessageType>> publisher_;
};

}  // namespace components

}  // namespace hil