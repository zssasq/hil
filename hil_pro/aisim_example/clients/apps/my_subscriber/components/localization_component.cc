#include "components/localization_component.h"

#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

namespace hil {
namespace components {

void LocalizationSensor::getQuaterniond() {
    glm::quat rollQuat = glm::quat(glm::vec3(local_rotation.roll, 0.0f, 0.0f));
    glm::quat pitchQuat =
        glm::quat(glm::vec3(0.0f, local_rotation.pitch, 0.0f));
    glm::quat yawQuat = glm::quat(glm::vec3(0.0f, 0.0f, local_rotation.yaw));

    // 组合欧拉角旋转，按照XYZ顺序
    quaternion = yawQuat * pitchQuat * rollQuat;
}

void LocalizationSensor::updateStepInfo(
    std::shared_ptr<assvi::VehicleMessage> vehicle_data_ptr,
    std::shared_ptr<assii::ImuMessage>     imu_data_ptr,
    std::shared_ptr<assgi::GpsMessage>     gps_data_ptr) {
    if (!is_initialized) {
        origin_point   = getPoseFromTransform(vehicle_data_ptr);
        is_initialized = true;
        LOG(INFO) << "init_pose, init_rotation is marked.";
    }

    getSequenceNum(vehicle_data_ptr);
    getLLH(gps_data_ptr);
    getVelocityENU(gps_data_ptr);
    getVelocityVCS(vehicle_data_ptr);
    getAccelerationVCS(vehicle_data_ptr);

    auto wcs_pose = getPoseFromTransform(vehicle_data_ptr);
    local_pose    = wcs_pose - origin_point;
    local_rotation =
        ExtractEulerZYX(vehicle_data_ptr->m_ego_motion.m_rt_transform);

    global_orientation = convertYawToNorthZero(local_rotation);

    getQuaterniond();

    getSteerWheelOffset(vehicle_data_ptr);
    getYawRate(vehicle_data_ptr);
}

bool LocalizationComponent::OnInit() {
    context_->CreateSubscriber<assvi::VehicleMessage>(
        "/vehicle_sensor/vehicle_sensor",
        [=](std::shared_ptr<assvi::VehicleMessage> msg) {
            vehicle_data_ptr_ = msg;
            LOG(INFO) << "Vehicle Msg, frame: " << msg->m_sequence_number;
        });
    context_->CreateSubscriber<assii::ImuMessage>(
        "/imu_sensor/imu_sensor", [=](std::shared_ptr<assii::ImuMessage> msg) {
            imu_data_ptr_ = msg;
            LOG(INFO) << "IMU Msg, frame: " << msg->m_sequence_number;
        });
    context_->CreateSubscriber<assgi::GpsMessage>(
        "/gps_sensor/gps_sensor", [=](std::shared_ptr<assgi::GpsMessage> msg) {
            gps_data_ptr_ = msg;
            LOG(INFO) << "GPS Msg, frame: " << msg->m_sequence_number;
        });

    publisher_ = context_->CreatePublisher<MessageType>(
        "/apps/localization/localization_data#0");

    return true;
}

bool LocalizationComponent::OnTick(uint64_t nano_ts) {
    if (vehicle_data_ptr_ && imu_data_ptr_ && gps_data_ptr_) {
        local_sensor_.updateStepInfo(
            vehicle_data_ptr_, imu_data_ptr_, gps_data_ptr_);

    } else {
        LOG(INFO) << "Waiting, vehicle_data_ptr, imu_data_ptr, gps_data_ptr "
                     "has nullptr.";
        return false;
    }

    auto localization_info = publisher_->NewMessage();

    // fill header
    zark::common::Header* header = localization_info->proto.mutable_header();
    header->set_timestamp_ns(nano_ts);
    header->set_sequence_num(local_sensor_.sequence_num);
    header->set_frame_id(0L);

    // fill loc_state
    localization_info->proto.set_loc_state(
        zark::localization::LocalizationState::LocalizationState_Normal);

    // fill loc_err_dat
    {
        zark::localization::LocalizationErrorData* loc_err_data =
            localization_info->proto.mutable_loc_err_data();
        loc_err_data->set_imu_error(
            zark::localization::IMUError::IMUError_NoError);
        loc_err_data->set_wheel_error(
            zark::localization::WheelError::WheelError_NoError);
        loc_err_data->set_gnss_error(
            zark::localization::GNSSError::GNSSError_NoError);
        loc_err_data->set_ins_error(
            zark::localization::INSError::INSError_NoError);
    }

    // fill global_pose
    {
        zark::localization::GlobalPoseInfo* global_pose =
            localization_info->proto.mutable_global_pose();

        // global_pose
        global_pose->mutable_global_pose()->set_lon(local_sensor_.llh.lon);
        global_pose->mutable_global_pose()->set_lat(local_sensor_.llh.lat);
        global_pose->mutable_global_pose()->set_height(
            local_sensor_.llh.height);

        // position_precision
        global_pose->mutable_position_precision()->set_x(
            local_sensor_.position_precision.x);
        global_pose->mutable_position_precision()->set_y(
            local_sensor_.position_precision.y);
        global_pose->mutable_position_precision()->set_z(
            local_sensor_.position_precision.z);

        // global_orientation roll,pitch,yaw
        global_pose->mutable_global_orientation()->set_yaw(
            local_sensor_.global_orientation.yaw);
        global_pose->mutable_global_orientation()->set_pitch(
            local_sensor_.global_orientation.pitch);
        global_pose->mutable_global_orientation()->set_roll(
            local_sensor_.global_orientation.roll);

        // velocity
        global_pose->mutable_velocity()->set_x(local_sensor_.velocity_enu.x);
        global_pose->mutable_velocity()->set_y(local_sensor_.velocity_enu.y);
        global_pose->mutable_velocity()->set_z(local_sensor_.velocity_enu.z);

        // acceleration
        global_pose->mutable_acceleration()->set_x(
            local_sensor_.acceleration.x);
        global_pose->mutable_acceleration()->set_y(
            local_sensor_.acceleration.y);
        global_pose->mutable_acceleration()->set_z(
            local_sensor_.acceleration.z);

        // misalignment_angle
        global_pose->mutable_misalignment_angle()->set_x(
            local_sensor_.misalignment_angle.x);
        global_pose->mutable_misalignment_angle()->set_y(
            local_sensor_.misalignment_angle.y);
        global_pose->mutable_misalignment_angle()->set_z(
            local_sensor_.misalignment_angle.z);

        // gyro_bias
        global_pose->mutable_gyro_bias()->set_x(local_sensor_.gyro_bias.x);
        global_pose->mutable_gyro_bias()->set_y(local_sensor_.gyro_bias.y);
        global_pose->mutable_gyro_bias()->set_z(local_sensor_.gyro_bias.z);

        // accel_bias
        global_pose->mutable_accel_bias()->set_x(local_sensor_.accel_bias.x);
        global_pose->mutable_accel_bias()->set_y(local_sensor_.accel_bias.y);
        global_pose->mutable_accel_bias()->set_z(local_sensor_.accel_bias.z);

        // CN0
        global_pose->set_cn0(local_sensor_.cn0);

        // global_pose_state
        global_pose->set_global_pose_state(
            zark::localization::GlobalPoseState::Normal);
    }

    // fill local_pose
    {
        zark::localization::OdometryInfo* local_pose =
            localization_info->proto.mutable_local_pose();

        // local_frame_counter
        local_pose->set_local_frame_counter(local_sensor_.local_frame_counter);

        // local_orientation
        local_pose->mutable_covariance()->Clear();
        local_pose->mutable_covariance()->Add(local_sensor_.covariance[0]);
        local_pose->mutable_covariance()->Add(local_sensor_.covariance[1]);

        // Pose6d
        local_pose->mutable_pose()->mutable_position()->set_x(
            local_sensor_.local_pose.x);
        local_pose->mutable_pose()->mutable_position()->set_y(
            local_sensor_.local_pose.y);
        local_pose->mutable_pose()->mutable_position()->set_z(
            local_sensor_.local_pose.z);
        local_pose->mutable_pose()->mutable_quaternion()->set_w(
            local_sensor_.quaternion.w);
        local_pose->mutable_pose()->mutable_quaternion()->set_x(
            local_sensor_.quaternion.x);
        local_pose->mutable_pose()->mutable_quaternion()->set_y(
            local_sensor_.quaternion.y);
        local_pose->mutable_pose()->mutable_quaternion()->set_z(
            local_sensor_.quaternion.z);

        // local_orientation
        local_pose->mutable_local_orientation()->set_yaw(
            local_sensor_.local_rotation.yaw);
        local_pose->mutable_local_orientation()->set_pitch(
            local_sensor_.local_rotation.pitch);
        local_pose->mutable_local_orientation()->set_roll(
            local_sensor_.local_rotation.roll);

        // velocity
        local_pose->mutable_velocity()->set_x(local_sensor_.velocity_vcs.x);
        local_pose->mutable_velocity()->set_y(local_sensor_.velocity_vcs.y);
        local_pose->mutable_velocity()->set_z(local_sensor_.velocity_vcs.z);

        // acceleration
        local_pose->mutable_acceleration()->set_x(
            local_sensor_.acceleration_vcs.x);
        local_pose->mutable_acceleration()->set_y(
            local_sensor_.acceleration_vcs.y);
        local_pose->mutable_acceleration()->set_z(
            local_sensor_.acceleration_vcs.z);

        // yawrate
        local_pose->set_yawrate(local_sensor_.yawrate);

        // timestamp
        local_pose->set_timestamp((nano_ts - 300) * 1e-9);

        // steeringwheel_offset
        local_pose->set_steeringwheel_offset(local_sensor_.steer_wheel_offset);

        // vel_move_state
        if (local_sensor_.velocity_enu.x > 0.05) {
            local_pose->set_vel_move_state(
                zark::localization::VelMovementState::LOCAT_CONSTSPD_FOR);
        } else {
            local_pose->set_vel_move_state(
                zark::localization::VelMovementState::LOCAT_STILL);
        }

        // dpose
        local_pose->mutable_dpose()->mutable_position()->set_x(0);
        local_pose->mutable_dpose()->mutable_position()->set_y(0);
        local_pose->mutable_dpose()->mutable_position()->set_z(0);
        local_pose->mutable_dpose()->mutable_quaternion()->set_w(1);
        local_pose->mutable_dpose()->mutable_quaternion()->set_x(0);
        local_pose->mutable_dpose()->mutable_quaternion()->set_y(0);
        local_pose->mutable_dpose()->mutable_quaternion()->set_z(0);

        // surface_dpitch
        local_pose->set_surface_dpitch(0);
        local_pose->set_distance(local_sensor_.local_pose.Normal());
    }

    // fill the local_to_global_info
    {
        zark::localization::ReferenceFrameTransformT* local_to_global_info =
            localization_info->proto.mutable_local_to_global_info();

        local_to_global_info->mutable_orientation()->set_yaw(
            local_sensor_.local_rotation.yaw);
        local_to_global_info->mutable_orientation()->set_pitch(
            local_sensor_.local_rotation.pitch);
        local_to_global_info->mutable_orientation()->set_roll(
            local_sensor_.local_rotation.roll);

        local_to_global_info->mutable_local_to_enu_t()->set_x(0);
        local_to_global_info->mutable_local_to_enu_t()->set_y(0);
        local_to_global_info->mutable_local_to_enu_t()->set_z(0);

        local_to_global_info->mutable_global_origin()->set_lon(
            local_sensor_.llh.lon);
        local_to_global_info->mutable_global_origin()->set_lat(
            local_sensor_.llh.lat);
        local_to_global_info->mutable_global_origin()->set_height(
            local_sensor_.llh.height);
    }

    LOG(INFO) << "Pub localizaiton topic, frame: "
              << local_sensor_.sequence_num;

    publisher_->Pub(localization_info);
    return true;
}

}  // namespace components
}  // namespace hil
