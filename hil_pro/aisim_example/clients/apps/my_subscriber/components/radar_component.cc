#include "components/radar_component.h"

namespace hil {
namespace components {

bool RadarComponent::OnInit() {
    context_->CreateSubscriber<assr::RadarMessage>("/radar_sensor/front_radar",
        [=](std::shared_ptr<assr::RadarMessage> msg_f) {
            radar_f_data_ = msg_f;
            LOG(INFO) << "Radar Msg, frame: " << msg_f->m_sequence_number
                      << " #: " << msg_f->m_objects.size();
        });
    // context_->CreateSubscriber<assr::RadarMessage>(
    //     "/radar_sensor/radar_sensor_rl",
    //     [=](std::shared_ptr<assr::RadarMessage> msg_rl) {
    //         radar_rl_data_ = msg_rl;
    //     });
    // context_->CreateSubscriber<assr::RadarMessage>(
    //     "/radar_sensor/radar_sensor_rr",
    //     [=](std::shared_ptr<assr::RadarMessage> msg_rr) {
    //         radar_rr_data_ = msg_rr;
    //     });

    publisher_f_ = context_->CreatePublisher<zc::FrontRadarMsg>(
        "/cheryos/vehicle_service/front_radar_data#0");
    // publisher_rl_ = context_->CreatePublisher<zc::CornerRadarMsg>(
    //     "/cheryos/vehicle_service/rear_left_radar_data#0");
    // publisher_rr_ = context_->CreatePublisher<zc::CornerRadarMsg>(
    //     "/cheryos/vehicle_service/rear_right_radar_data#0");

    return true;
}

bool RadarComponent::OnTick(uint64_t nano_ts) {
    if (radar_f_data_) {
        ProcessFrontRadar(publisher_f_, radar_f_data_, nano_ts);
    }
    if (radar_rl_data_) {
        ProcessCornerRader(publisher_rl_, radar_rl_data_, nano_ts);
    }
    if (radar_rr_data_) {
        ProcessCornerRader(publisher_rr_, radar_rr_data_, nano_ts);
    }
    return true;
}

zc::ObjType ObjTypeAisim2PilFront(std::string objname) {
    if (objname.compare("Pedestrian") == 0) {
        return zc::ObjType::PEDESTRIAN;
    } else if (objname.compare("Car") == 0) {
        return zc::ObjType::FOUR_WHEELS;
    } else if (objname.compare("Truck") == 0) {
        return zc::ObjType::FOUR_WHEELS;
    } else if (objname.compare("Trailer") == 0) {
        return zc::ObjType::FOUR_WHEELS;
    } else if (objname.compare("Bicycle") == 0) {
        return zc::ObjType::TWO_WHEELS;
    } else if (objname.compare("Motorcycle") == 0) {
        return zc::ObjType::TWO_WHEELS;
    } else {
        return zc::ObjType::TYPE_UNKNOW;
    }
}

zc::ObjSubType ObjSubtypeAisim2PilFront(std::string objname) {
    if (objname.compare("Pedestrian") == 0) {
        return zc::ObjSubType::WIDE;
    } else if (objname.compare("Car") == 0) {
        return zc::ObjSubType::PASSENGER_CAR;
    } else if (objname.compare("Truck") == 0) {
        return zc::ObjSubType::TRUCK;
    } else if (objname.compare("Trailer") == 0) {
        return zc::ObjSubType::TRUCK;
    } else if (objname.compare("Bicycle") == 0) {
        return zc::ObjSubType::BICYCLE;
    } else if (objname.compare("Motorcycle") == 0) {
        return zc::ObjSubType::MOTORCYCLE;
    } else {
        return zc::ObjSubType::SUB_TYPE_UNKNOW;
    }
}

zc::ObjDetSts ObjDetStsAisim2PilFront(
    assr::RadarObject::MeasurementState msr_sts) {
    switch (msr_sts) {
        case assr::RadarObject::MeasurementState::NoObject:
            return zc::ObjDetSts::PREDICTED_COASTED;
        case assr::RadarObject::MeasurementState::NewObject:
            return zc::ObjDetSts::NEW;
        case assr::RadarObject::MeasurementState::ObjectNotMeasured:
            return zc::ObjDetSts::DET_STS_UNKNOW;
        case assr::RadarObject::MeasurementState::ObjectMeasured:
            return zc::ObjDetSts::TRACKING_UPDATED_MEASURED;
    }
    return zc::ObjDetSts::PREDICTED_COASTED;
}

zc::ObjMotionMode ObjMotionModeAisim2PilFront(
    assr::RadarObject::DynamicProperty dymic_propty) {
    switch (dymic_propty) {
        case assr::RadarObject::DynamicProperty::Moving:
            return zc::ObjMotionMode::MOVING;
        case assr::RadarObject::DynamicProperty::Oncoming:
            return zc::ObjMotionMode::MOVING;
        case assr::RadarObject::DynamicProperty::Standing:
            return zc::ObjMotionMode::STATIC;
        case assr::RadarObject::DynamicProperty::Stopped:
            return zc::ObjMotionMode::STOPPED;
        case assr::RadarObject::DynamicProperty::Unclassified:
            return zc::ObjMotionMode::MOT_MODE_UNKNOWN;
        default:
            return zc::ObjMotionMode::MOT_MODE_UNKNOWN;
    }
}

// zc::ObjMotionDirection ObjMotionDirectionAisim2Pil() {}

int MovingStsAisim2PilFront(assr::RadarObject::DynamicProperty dynamic_propty) {
    switch (dynamic_propty) {
        case assr::RadarObject::DynamicProperty::Unclassified:
            return 0;  // 0:no target
        case assr::RadarObject::DynamicProperty::Standing:
            return 2;  // 2:static
        case assr::RadarObject::DynamicProperty::Stopped:
            return 2;
        case assr::RadarObject::DynamicProperty::Moving:
            return 1;  // 1:moving
        case assr::RadarObject::DynamicProperty::Oncoming:
            return 1;
        default:
            return 3;  // 3:invalid
    }
}

void RadarComponent::ProcessFrontRadar(
    const common::Publisher<zc::FrontRadarMsg>::Ptr& publisher,
    const std::shared_ptr<assr::RadarMessage>        msg,
    const uint64_t                                   nano_ts) {
    auto data_f = publisher->NewMessage();
    // // 1 zark.common.Header header
    // zark::common::Header* header = data_f->proto.mutable_header();
    // header->set_timestamp_ns(nano_ts);
    // header->set_frame_id(msg->m_sequence_number);      // DZViewer NO data
    // header->set_sequence_num(msg->m_sequence_number);  // DZViewer NO data
    // 2 zark.common.CoordinateSystem front_radar_obj_cs 目标坐标系
    data_f->proto.set_front_radar_obj_cs(
        zark::common::CoordinateSystem::VEHICLE_COOR);
    // 3 FrontRadarSupplier front_radar_supplier 前雷达供应商
    data_f->proto.set_front_radar_supplier(zc::FrontRadarSupplier::BOSCH);
    // 4 zark.common.RadarId front_radar_id 雷达编号
    data_f->proto.set_front_radar_id(zark::common::RadarId::FRONT_RADAR);
    // 5 FrontRadarObjectArray front_radar_object
    zc::FrontRadarObjectArray* front_radar_obj_ary =
        data_f->proto.mutable_front_radar_object();
    front_radar_obj_ary->set_obj_cnt(msg->m_objects.size());
    front_radar_obj_ary->set_timestamp(
        nano_ts / 1'000'000);  // DZViewer NO data
    front_radar_obj_ary->set_timestamp_status(8);
    front_radar_obj_ary->set_time_latency((nano_ts / 1'000'000) % 65536);
    front_radar_obj_ary->set_obj_hdr_alive_ctr(
        (msg->m_timestamp.count() / 10000) % 256);
    // zc::FrontRadarState* radar_f_sts =
    //     front_radar_obj_ary->mutable_front_radar_state();
    // radar_f_sts->set_state_status_h_w_err(0);       // DZViewer NO data
    // radar_f_sts->set_state_status_blk(0);           // DZViewer NO data
    // radar_f_sts->set_state_status_mis_align(0);     // DZViewer NO data
    // radar_f_sts->set_state_det_fail(0);             // DZViewer NO data
    // radar_f_sts->set_state_out_voltage(0);          // DZViewer NO data
    // radar_f_sts->set_state_over_temperature(0);     // DZViewer NO data
    // radar_f_sts->set_state_receive_can_timeout(0);  // DZViewer NO data
    // radar_f_sts->set_state_receive_can_invaild(0);  // DZViewer NO data
    // radar_f_sts->set_state_rfboard_work_state(0);   // DZViewer NO data
    // radar_f_sts->set_state_not_configured(0);       // DZViewer NO data
    // radar_f_sts->set_state_parameter_invalid(0);    // DZViewer NO data
    // radar_f_sts->set_state_work_status(
    //     zc::FrontStateWorkStatus::NO_ERROR);  // DZViewer NO data
    for (size_t i = 0; i < 32; ++i) {
        if (i < msg->m_objects.size()) {
            zc::FrontRadarObject* radar_f_obj =
                front_radar_obj_ary->add_front_radar_objects();
            radar_f_obj->set_obj_alive_cnt(
                (msg->m_timestamp.count() / 10000) % 256);  // 1 range: 0-255
            radar_f_obj->set_obj_id(
                msg->m_objects[i].m_id % 32);  // 2 range: 0-127
            radar_f_obj->set_obj_exist_prob(
                msg->m_objects[i].m_probability_of_existence *
                100);  // 3 range: 0-100
            radar_f_obj->set_obj_obstacle_prob(
                msg->m_objects[i].m_probability_of_obstacle *
                34);  // 4  range: 0-100
            // radar_f_obj->set_obj_obstacle_prob_valid(true);
            // radar_f_obj->set_obj_center_dx(
            //     msg->m_objects[i]
            //         .m_obb_center_in_sensor_space.x);  // 5 DZ Doesn't use
            // radar_f_obj->set_obj_center_dy(
            //     msg->m_objects[i]
            //         .m_obb_center_in_sensor_space.y);  // 6 DZ Doesn't use
            // radar_f_obj->set_obj_center_dis_valid(0);  // 8
            radar_f_obj->set_obj_closest_dx(
                msg->m_objects[i].m_obb_center_in_sensor_space.x);  //
            radar_f_obj->set_obj_closest_dy(
                msg->m_objects[i].m_obb_center_in_sensor_space.y);
            radar_f_obj->set_obj_vx(
                msg->m_objects[i].m_velocity_in_sensor_space.x);
            radar_f_obj->set_obj_vy(
                msg->m_objects[i].m_velocity_in_sensor_space.y);
            radar_f_obj->set_obj_ax(
                msg->m_objects[i].m_acceleration_in_sensor_space.x);
            radar_f_obj->set_obj_ay(
                msg->m_objects[i].m_acceleration_in_sensor_space.y);
            radar_f_obj->set_obj_closest_dx_var(
                std::pow(radar_config_info.position_noise_st_dev_xyz.x, 2));
            radar_f_obj->set_obj_closest_dy_var(
                std::pow(radar_config_info.position_noise_st_dev_xyz.y, 2));
            radar_f_obj->set_obj_vx_var(
                std::pow(radar_config_info.velocity_noise_st_dev_xyz.x, 2));
            radar_f_obj->set_obj_vy_var(std::pow(
                radar_config_info.velocity_noise_st_dev_xyz.y, 2));  // 14;
            radar_f_obj->set_obj_ax_var(std::pow(
                radar_config_info.acceleration_noise_st_dev_xyz.x, 2));  // 15
            radar_f_obj->set_obj_ay_var(std::pow(
                radar_config_info.acceleration_noise_st_dev_xyz.y, 2));  // 16
            // radar_f_obj->set_obj_heading(
            //     0);  // Bosch radar valid state is invalid, not used for now
            // radar_f_obj->set_obj_heading_valid(0);
            radar_f_obj->set_obj_type(
                ObjTypeAisim2PilFront(msg->m_objects[i].m_class));
            radar_f_obj->set_obj_sub_type(
                ObjSubtypeAisim2PilFront(msg->m_objects[i].m_class));
            radar_f_obj->set_obj_type_conf(100);
            radar_f_obj->set_obj_asil_flag(zc::ObjAsilFlag::FALSE);
            radar_f_obj->set_obj_width(msg->m_objects[i].m_width);
            radar_f_obj->set_obj_length(msg->m_objects[i].m_length);
            radar_f_obj->set_obj_height(1.5);
            // radar_f_obj->set_obj_height_valid(1);
            // radar_f_obj->set_obj_elevation_conf(100);
            // radar_f_obj->set_obj_elevation_status(
            // zc::ObjElevationStatus::ELE_STS_UNKNOWN);
            radar_f_obj->set_obj_rcs(msg->m_objects[i].m_rcs);
            // radar_f_obj->set_obj_rcs_valid(1);
            radar_f_obj->set_obj_motion_mode(ObjMotionModeAisim2PilFront(
                msg->m_objects[i]
                    .m_dynamic_property));  // 0:unknown 1:moving
                                            // 2:stopped 3:stationary
            radar_f_obj->set_obj_motion_direction(
                zc::ObjMotionDirection::HOMOGENEOUS);  // function required
            radar_f_obj->set_obj_det_sts(ObjDetStsAisim2PilFront(
                msg->m_objects[i]
                    .m_measurement_state));       // 0:default 1:new_det_target
                                                  // 2:tracking_target
                                                  // 3:prediction_target
            radar_f_obj->set_obj_track_frame(0);  // 26; // range: 0-255
        } else {
            zc::FrontRadarObject* radar_f_obj =
                front_radar_obj_ary->add_front_radar_objects();
            // radar_f_obj->set_obj_alive_cnt(
            //     (msg->m_timestamp.count() / 10000) % 256);  // 1 range: 0-255
            // radar_f_obj->set_obj_id(127-i);  // 2 range: 0-127
            // radar_f_obj->set_obj_exist_prob(100);  // 3 range: 0-100
            // radar_f_obj->set_obj_obstacle_prob(100);  // 4  range: 0-100
            // radar_f_obj->set_obj_obstacle_prob_valid(true);
            // radar_f_obj->set_obj_center_dx(10);  // 5 DZ Doesn't use
            // radar_f_obj->set_obj_center_dy(10);  // 6 DZ Doesn't use
            // radar_f_obj->set_obj_center_dis_valid(0);  // 8
            // radar_f_obj->set_obj_closest_dx(10);  //
            // radar_f_obj->set_obj_closest_dy(10);
        }
    }
    // // 6 FrontRadarRawDataArray front_radar_raw_data
    // zc::FrontRadarRawDataArray* raw_data_ary =
    //     data_f->proto.mutable_front_radar_raw_data();
    // raw_data_ary->set_loc_cnt(0);  // TODO
    // raw_data_ary->set_timestamp(nano_ts / 1'000'000);
    // raw_data_ary->set_timestamp_status(8);
    // raw_data_ary->set_time_latency((nano_ts / 1'000'000) % 65536);
    // raw_data_ary->set_loc_hdr_alive_ctr(
    //     (msg->m_timestamp.count() / 10000) % 256);

    // zc::FrontRadarState* radar_f_sts_rd =
    //     raw_data_ary->mutable_front_radar_state();
    // radar_f_sts_rd->set_state_status_h_w_err(0);
    // radar_f_sts_rd->set_state_status_blk(0);
    // radar_f_sts_rd->set_state_status_mis_align(0);
    // radar_f_sts_rd->set_state_det_fail(0);
    // radar_f_sts_rd->set_state_out_voltage(0);
    // radar_f_sts_rd->set_state_over_temperature(0);
    // radar_f_sts_rd->set_state_receive_can_timeout(0);
    // radar_f_sts_rd->set_state_receive_can_invaild(0);
    // radar_f_sts_rd->set_state_rfboard_work_state(0);
    // radar_f_sts_rd->set_state_not_configured(0);
    // radar_f_sts_rd->set_state_parameter_invalid(0);
    // radar_f_sts_rd->set_state_work_status(zc::FrontStateWorkStatus::NO_ERROR);

    // for (size_t i = 0; i < msg->m_objects.size(); ++i) {
    //     zc::FrontRadarRawData* radar_f_rawdata =
    //         raw_data_ary->add_front_radar_raw_data();
    //     radar_f_rawdata->set_loc_alive_cnt(
    //         (msg->m_timestamp.count() / 10000) % 256);  // 1 range: 0-255
    //     radar_f_rawdata->set_loc_id(msg->m_objects[i].m_id % 128);  // 2
    //     // radar_f_rawdata->set_loc_vr(msg->m_targets[i].m_velocity_mps.x);
    //     //
    //     // 3 radar_f_rawdata->set_loc_dr(msg->m_targets[i].m_position_m.x);
    //     // 4
    //     // radar_f_rawdata->set_loc_theta(
    //     //     msg->m_targets[i].m_azimuth / 57.3);  // 5
    //     // radar_f_rawdata->set_loc_phi(
    //     //     msg->m_targets[i].m_elevation / 57.3);                   // 6
    //     // radar_f_rawdata->set_loc_snr(msg->m_targets[i].m_power_db);  // 7
    //     // radar_f_rawdata->set_loc_rcs(
    //     //     10 * log10(msg->m_targets[i].m_rcs_m2));  // 8 m2->dBsm
    //     radar_f_rawdata->set_loc_dr_vr_qlty(100);                   // 9
    //     radar_f_rawdata->set_loc_theta_qlty(100);                   // 10
    //     radar_f_rawdata->set_loc_phi_qlty(100);                     // 11
    //     radar_f_rawdata->set_loc_dr_vr_theta_phi_qlty_valid(true);  // 12
    //     radar_f_rawdata->set_loc_qlty(100);                         // 13
    //     radar_f_rawdata->set_loc_qlty_valid(0);                     // 14
    //     radar_f_rawdata->set_loc_motion_sts(MovingStsAisim2PilFront(
    //         msg->m_objects[i].m_dynamic_property));    // 15
    //     radar_f_rawdata->set_loc_motion_sts_valid(0);  // 16
    // }

    LOG(INFO) << "Pub front radar topic";
    publisher->Pub(data_f);
}

zc::CoreRadarObjType ObjTypeAisim2PilCorner(std::string objname) {
    if (objname.compare("Pedestrian") == 0) {
        return zc::CoreRadarObjType::OBJTYPE_PEDESTRIAN;
    } else if (objname.compare("Car") == 0) {
        return zc::CoreRadarObjType::OBJTYPE_CAR;
    } else if (objname.compare("Truck") == 0) {
        return zc::CoreRadarObjType::OBJTYPE_TRUCK;
    } else if (objname.compare("Trailer") == 0) {
        return zc::CoreRadarObjType::OBJTYPE_TRUCK;
    } else if (objname.compare("Bicycle") == 0) {
        return zc::CoreRadarObjType::OBJTYPE_BICYCLE_MOTORCYCLE;
    } else if (objname.compare("Motorcycle") == 0) {
        return zc::CoreRadarObjType::OBJTYPE_BICYCLE_MOTORCYCLE;
    } else {
        return zc::CoreRadarObjType::OBJTYPE_UNKNOWN;
    }
}

zc::ObjMotionStatus MotionStsAisim2PilCorner(
    assr::RadarObject::DynamicProperty dynamic_propty) {
    switch (dynamic_propty) {
        case assr::RadarObject::DynamicProperty::Unclassified:
            return zc::ObjMotionStatus::OBJMOTIONSTATUS_REVERSE;
        case assr::RadarObject::DynamicProperty::Standing:
            return zc::ObjMotionStatus::OBJMOTIONSTATUS_STATIONARY;
        case assr::RadarObject::DynamicProperty::Stopped:
            return zc::ObjMotionStatus::OBJMOTIONSTATUS_STOP;
        case assr::RadarObject::DynamicProperty::Moving:
            return zc::ObjMotionStatus::OBJMOTIONSTATUS_HOMODROMOUS;
        case assr::RadarObject::DynamicProperty::Oncoming:
            return zc::ObjMotionStatus::OBJMOTIONSTATUS_CROSSING;
        default:
            return zc::ObjMotionStatus::OBJMOTIONSTATUS_REVERSE;
    }
}

void RadarComponent::ProcessCornerRader(
    const common::Publisher<zc::CornerRadarMsg>::Ptr& publisher,
    const std::shared_ptr<assr::RadarMessage>         msg,
    const uint64_t                                    nano_ts) {
    auto data_c = publisher->NewMessage();
    // 1 zark.common.Header header
    zark::common::Header* header = data_c->proto.mutable_header();
    header->set_timestamp_ns(nano_ts);
    header->set_frame_id(msg->m_sequence_number);
    header->set_sequence_num(msg->m_sequence_number);
    // 2 zark.common.CoordinateSystem corner_radar_obj_cs  角雷达目标物参考系
    data_c->proto.set_corner_radar_obj_cs(
        zark::common::CoordinateSystem::VEHICLE_COOR);
    // 3 CornerRadarSupplier corner_radar_supplier 前雷达供应商
    data_c->proto.set_corner_radar_supplier(zc::CornerRadarSupplier::DESAY);
    // 4 zark.common.RadarId corner_radar_id 雷达编号
    data_c->proto.set_corner_radar_id(zark::common::RadarId::REAR_LEFT_RADAR);
    // 5 CornerRadarObjectArray corner_radar_object
    zc::CornerRadarObjectArray* corner_radar_obj_ary =
        data_c->proto.mutable_corner_radar_object();
    corner_radar_obj_ary->set_timestamp(nano_ts / 1'000'000);
    corner_radar_obj_ary->set_timestamp_state(8);
    corner_radar_obj_ary->set_obj_count(msg->m_objects.size());
    corner_radar_obj_ary->set_time_latency((nano_ts / 1'000'000) % 65536);
    corner_radar_obj_ary->set_hdr_rollg_ctr(
        (msg->m_timestamp.count() / 10000) % 256);
    zc::CornerRadarState* radar_c_sts =
        corner_radar_obj_ary->mutable_corner_radar_state();
    radar_c_sts->set_state_status_blk(0);
    radar_c_sts->set_state_work_status(zc::CornerStateWorkStatus::ACTIVE);
    radar_c_sts->set_header_dtc(0);
    for (size_t i = 0; i < msg->m_objects.size(); ++i) {
        zc::CornerRadarObject* corner_radar_obj =
            corner_radar_obj_ary->add_corner_radar_objects();
        corner_radar_obj->set_obj_roling_counter(
            (msg->m_timestamp.count() / 10000) % 256);  // range: 0-255
        corner_radar_obj->set_obj_id(
            msg->m_objects[i].m_id % 128);  // range: 0-127
        corner_radar_obj->set_obj_valid(
            1);  // 目标是否有效   0: not valid  1:valid
        corner_radar_obj->set_obj_exist_prob(
            msg->m_objects[i]
                .m_probability_of_existence);  // 目标物存在概率  range: 0-1.0
        corner_radar_obj->set_obj_type(
            ObjTypeAisim2PilCorner(msg->m_objects[i].m_class));  // 0: unknown
        corner_radar_obj->set_obj_type_conf(
            1.0);  // 目标类型置信度   range: 0 - 1.0
        corner_radar_obj->set_obj_motion_status(MotionStsAisim2PilCorner(
            msg->m_objects[i].m_dynamic_property));  // 目标运动状态
        corner_radar_obj->set_obj_motion_status_prob(
            1);  //目标运动状态置信度  range: 0 - 1.0
        corner_radar_obj->set_obj_measured(1);  // 0: not measured  1: measured
        // --------------- todo ---------------
        corner_radar_obj->set_obj_heading(0);  // TODO // 航向角   unit：rad
        corner_radar_obj->set_obj_heading_var(1);  // 航向角方差
        corner_radar_obj->set_obj_width(msg->m_objects[i].m_width);    // unit:m
        corner_radar_obj->set_obj_length(msg->m_objects[i].m_length);  // unit:m
        corner_radar_obj->set_obj_height(1.5);                         // unit:m
        corner_radar_obj->set_obj_width_var(1);   // 宽度置信度
        corner_radar_obj->set_obj_length_var(1);  // 长度置信度
        corner_radar_obj->set_obj_height_var(1);  // 高度置信度
        corner_radar_obj->set_obj_closest_dx(
            msg->m_objects[i]
                .m_obb_center_in_sensor_space.x);  // TODO // 最近点纵向距离
        corner_radar_obj->set_obj_closest_dy(
            msg->m_objects[i]
                .m_obb_center_in_sensor_space.y);  // TODO // 最近点横向距离
        corner_radar_obj->set_obj_vx(
            msg->m_objects[i]
                .m_velocity_in_sensor_space.x);  // 目标纵向相对速度	unit:m/s
        corner_radar_obj->set_obj_vy(
            msg->m_objects[i]
                .m_velocity_in_sensor_space.y);  // 目标横向相对速度	unit:m/s
        corner_radar_obj->set_obj_ax(
            msg->m_objects[i]
                .m_acceleration_in_sensor_space.x);  // 目标纵向相对加速度
                                                     // unit:m/s^2
        corner_radar_obj->set_obj_ay(
            msg->m_objects[i]
                .m_acceleration_in_sensor_space.y);  // 目标横向相对加速度
                                                     // unit:m/s^2
        corner_radar_obj->set_obj_closest_dx_var(
            std::pow(radar_config_info.position_noise_st_dev_xyz.x,
                2));  // 最近点纵向距离方差	unit:m^2
        corner_radar_obj->set_obj_closest_dy_var(
            std::pow(radar_config_info.position_noise_st_dev_xyz.y,
                2));  // 最近点横向距离方差	unit:m^2
        corner_radar_obj->set_obj_vx_var(
            std::pow(radar_config_info.velocity_noise_st_dev_xyz.x,
                2));  // 目标纵向相对速度方差	unit:m^2/s^2
        corner_radar_obj->set_obj_vy_var(
            std::pow(radar_config_info.velocity_noise_st_dev_xyz.y,
                2));  // 目标横向相对速度方差	unit:m^2/s^2
        corner_radar_obj->set_obj_ax_var(
            std::pow(radar_config_info.acceleration_noise_st_dev_xyz.x,
                2));  // 目标纵向相对加速度方差	unit:m^2/s^4
        corner_radar_obj->set_obj_ay_var(
            std::pow(radar_config_info.acceleration_noise_st_dev_xyz.y,
                2));  // 目标横向相对加速度方差	unit:m^2/s^4
    };
    // 6 CornerRadarRawDataArray corner_radar_raw_data
    zc::CornerRadarRawDataArray* corner_radar_raw_data_array =
        data_c->proto.mutable_corner_radar_raw_data();
    corner_radar_raw_data_array->set_timestamp(nano_ts / 1'000'000);
    corner_radar_raw_data_array->set_timestamp_state(8);
    corner_radar_raw_data_array->set_loc_count(0);
    corner_radar_raw_data_array->set_time_latency(
        (nano_ts / 1'000'000) % 65536);
    corner_radar_raw_data_array->set_hdr_rollg_ctr(
        (msg->m_timestamp.count() / 10000) % 256);
    zc::CornerRadarState* corner_radar_status =
        corner_radar_raw_data_array->mutable_corner_radar_state();
    corner_radar_status->set_state_status_blk(0);
    corner_radar_status->set_state_work_status(
        zc::CornerStateWorkStatus::ACTIVE);
    corner_radar_status->set_header_dtc(0);
    for (size_t i = 0; i < msg->m_objects.size(); ++i) {
        zc::CornerRadarRawData* corner_radar_raw_data =
            corner_radar_raw_data_array->add_corner_radar_raw_data();
        corner_radar_raw_data->set_obj_roling_counter(
            (msg->m_timestamp.count() / 10000) % 256);
        corner_radar_raw_data->set_loc_id(msg->m_objects[i].m_id % 128);
        // corner_radar_raw_data->set_loc_vr(msg->m_targets[i].m_velocity_mps.x);
        // corner_radar_raw_data->set_loc_dr(msg->m_targets[i].m_position_m.x);
        // corner_radar_raw_data->set_loc_theta(
        // msg->m_targets[i].m_azimuth / 57.3);
        // corner_radar_raw_data->set_loc_phi(
        // msg->m_targets[i].m_elevation / 57.3);
        // corner_radar_raw_data->set_loc_snr(msg->m_targets[i].m_power_db);
        // corner_radar_raw_data->set_loc_rcs(
        //     10 * log10(msg->m_targets[i].m_rcs_m2));
        corner_radar_raw_data->set_loc_dr_vr_qlty(1);
        corner_radar_raw_data->set_loc_theta_phi_qlty(1);
        corner_radar_raw_data->set_loc_probability(1);
    }
    // 7 CornerRadarFunctionSts corner_radar_function_sts
    zc::CornerRadarFunctionSts* corner_radar_function_sts =
        data_c->proto.mutable_corner_radar_function_sts();
    corner_radar_function_sts->set_rlcr_sys_st(
        zc::ECrSysSts::ECRSYSSTS_ON);                // 1
    corner_radar_function_sts->set_rlcr_blk_sts(1);  // 2
    corner_radar_function_sts->set_rlcr_bsd_warn(
        zc::EWarnState::EWARNSTATE_NO_WARNING);  // 3
    corner_radar_function_sts->set_rlcr_dow_warn(
        zc::EWarnState::EWARNSTATE_NO_WARNING);  // 4
    corner_radar_function_sts->set_rlcr_rcw_warn(
        zc::EWarnState::EWARNSTATE_NO_WARNING);        // 5
    corner_radar_function_sts->set_rlcr_rcta_warn(1);  // 6
    corner_radar_function_sts->set_rlcr_rctb_warn(1);
    corner_radar_function_sts->set_rlcr_bsd_lcw_on_off_sts(
        zc::EOnOffSts::EONOFFSTS_ON);
    corner_radar_function_sts->set_rlcr_dow_on_off_sts(
        zc::EOnOffSts::EONOFFSTS_ON);
    corner_radar_function_sts->set_rlcr_rcw_on_off_sts(
        zc::EOnOffSts::EONOFFSTS_ON);
    corner_radar_function_sts->set_rlcr_rcta_on_off_sts(
        zc::EOnOffSts::EONOFFSTS_ON);
    corner_radar_function_sts->set_rlcr_rctb_on_off_sts(
        zc::EOnOffSts::EONOFFSTS_ON);
    corner_radar_function_sts->set_rrcr_sys_st(zc::ECrSysSts::ECRSYSSTS_ON);
    corner_radar_function_sts->set_rrcr_blk_sts(1);
    corner_radar_function_sts->set_rrcr_bsd_warn(
        zc::EWarnState::EWARNSTATE_NO_WARNING);
    corner_radar_function_sts->set_rrcr_dow_warn(
        zc::EWarnState::EWARNSTATE_NO_WARNING);
    corner_radar_function_sts->set_rrcr_rcta_warn(1);
    corner_radar_function_sts->set_rrcr_rctb_warn(1);
    corner_radar_function_sts->set_rlcr_rctb_req(1);
    corner_radar_function_sts->set_rlcr_ctrl_accel(0.1);
    corner_radar_function_sts->set_raeb_req(1);
    corner_radar_function_sts->set_raeb_sw_sts(zc::EOnOffSts::EONOFFSTS_ON);
    corner_radar_function_sts->set_raeb_ctrl_accel(0.1);
    corner_radar_function_sts->set_raeb_warn(1);

    publisher->Pub(data_c);
}

}  // namespace components
}  // namespace hil
