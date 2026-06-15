#include "localization_component.h"
#include <chrono>
#include <random>


double generateRandomDouble() {
    static std::random_device rd;                      // 随机数种子
    static std::mt19937 gen(rd());                     // Mersenne Twister 生成器
    static std::uniform_real_distribution<double> dist(-1.0, 1.0);  // 均匀分布

    return dist(gen);
}

namespace hil {
namespace components {

    double randDouble(double a, double b)
    {
        static std::mt19937 gen{std::random_device{}()};
        std::uniform_real_distribution<double> dist(a, b);
        return dist(gen);   // [a, b)
    }



    double TimestamptoNMEATime(int64_t timestamp_ns) {
        using namespace std::chrono;
        nanoseconds ns_since_epoch(timestamp_ns);

        time_t utc_seconds = duration_cast<seconds>(ns_since_epoch).count();
        auto fractional_ns = ns_since_epoch % seconds(1);

        std::tm *utc_tm = std::gmtime(&utc_seconds);

        int h = utc_tm->tm_hour;
        int m = utc_tm->tm_min;
        int s = utc_tm->tm_sec;

        double fractional_sec = fractional_ns.count() / 1e9;

        double nmea_time = h * 10000 + m * 100 + s + fractional_sec;
        return nmea_time;
    }
    
    bool LocalizationComponent::OnInit() {
        context_->CreateSubscriber<assvi::VehicleMessage>(
            "/vehicle_sensor/vehicle_sensor",
            [=](std::shared_ptr<assvi::VehicleMessage> msg) {
                vehicle_data_ptr_ = msg;
                // LOG(INFO) << "Vehicle Msg, frame: " << *msg;
            });
        context_->CreateSubscriber<assii::ImuMessage>(
            "/imu_sensor/imu_sensor", [=](std::shared_ptr<assii::ImuMessage> msg) {
                imu_data_ptr_ = msg;
                // LOG(INFO) << "IMU Msg, frame: " << *msg;
            });
        context_->CreateSubscriber<assgi::GpsMessage>(
            "/gps_sensor/gps_sensor", [=](std::shared_ptr<assgi::GpsMessage> msg) {
                gps_data_ptr_ = msg;
                // LOG(INFO) << "GPS Msg, frame: " << *msg;
            });

        ins_pub_  = context_->CreatePublisher<InsMessage>("/sensor/ins");
        gnss_pub_ = context_->CreatePublisher<GnssMessage>("/sensor/gnss");
        imu_pub_  = context_->CreatePublisher<IMUMessage>("/sensor/imu");
        rtk_pub_  = context_->CreatePublisher<RtkMessage>("/sensor/dual_antenna_heading");
        ins_to_nav_pub_ = context_->CreatePublisher<InsToNavMessage>("/sensor/ins_to_nav");

        return true;
    }

    bool LocalizationComponent::OnTick(uint64_t nano_ts) {
        if (!vehicle_data_ptr_ || !imu_data_ptr_ || !gps_data_ptr_) {
            LOG(INFO) << "Waiting for vehicle_data_ptr_, imu_data_ptr_, gps_data_ptr_...";

            if (!vehicle_data_ptr_) {
                LOG(INFO) << "waiting for vehicle data ptr"  << vehicle_data_ptr_ ;
            }
            if (!imu_data_ptr_) {
                LOG(INFO) << "waiting for imu data ptr";
            }
            if (!gps_data_ptr_) {
                LOG(INFO) << "waiting for gps data ptr";
            }
            return false;
        }

        LOG(INFO) << "start localization.";

        // 数据准备
        float roll_rad = glm::radians(imu_data_ptr_->m_orientation_ned.roll); // 度转换成弧度
        float pitch_rad = glm::radians(imu_data_ptr_->m_orientation_ned.pitch);
        float heading_deg = gps_data_ptr_->m_heading;
        float ins_yaw_rad = glm::mod(glm::radians(heading_deg), glm::two_pi<float>());
        float rtk_heading = glm::mod(glm::radians(heading_deg) + glm::half_pi<float>(), glm::two_pi<float>());
        // double delta_transition_time_cost = 163309262; // 约1.6秒
        double delta_transition_time_cost = 0; // 约1.6秒
        double imu_delta_time_cost = 0;
        double ins_delta_time_cost = 0;  // -250000;



        // double ins_delta_ns =  1335382963;  // 3209848074; //      // ins: actualTime - header.time.nanosec
        // double imu_delta_ns =  1329356775;  // 3202997402;   //      // imu: actualTime - header.time.nanosec
        // double gnss_delta_ns = 1296250854;  // 3148037279;  //     // gnss: actualTime - header.time.nanosec
        // double rtk_delta_ns =  1300322698;  // 3158670229; //      // rtk: actualTime - header.time.nanosec
        // double ins_to_nav_delta_ns = -2534958;  // ins_to_nav: timestamp - header.time.nanosec


        double ins_delta_ns =  0;  // 3209848074; //      // ins: actualTime - header.time.nanosec
        double imu_delta_ns =  0;  // 3202997402;   //      // imu: actualTime - header.time.nanosec
        double gnss_delta_ns = 0;  // 3148037279;  //     // gnss: actualTime - header.time.nanosec
        double rtk_delta_ns =  0;  // 3158670229; //      // rtk: actualTime - header.time.nanosec
        double ins_to_nav_delta_ns = 0;  // ins_to_nav: timestamp - header.time.nanosec


        double x_noise = randDouble(0.0, 0.1);
        double y_noise = randDouble(0.0, 0.1);

        const auto& rt_transform_data = vehicle_data_ptr_->m_ego_motion.m_rt_transform;
        glm::mat4 rt_transform = glm::make_mat4(rt_transform_data.data());
        double sim_x = rt_transform[3][0] + x_noise;
        double sim_y = rt_transform[3][1] + y_noise;
        LOG(INFO) << "Ego current localization: " << sim_x << " " << sim_y << " " << x_noise << " " << y_noise;
        // std::cout << "sim_x: " << sim_x << ", sim_y: " << sim_y << std::endl;

        

        // // wuhan0429_0
        // // const double offset_x = 226740.8738 - 34.0862 + 1*3.1212; // 偏移量
        // // const double offset_y = 3378891.9571 - 11.5029 - 1*1.8; // 偏移量
        // const double offset_x = 226740.8738; // 偏移量
        // const double offset_y = 3378891.9571 + 11.5029 + 7; // 偏移量
        // double utm_easting = sim_x + offset_x;
        // double utm_northing = sim_y + offset_y;

        // int utm_zone = 50; // UTM区号
        // bool is_northern = true; // 是否在北半球
        // double lat_wgs, lon_wgs;
        // double lat_gcj, lon_gcj;
        
        // CoordConvert::utm_to_latlon(utm_easting, utm_northing, utm_zone, is_northern,   lat_wgs, lon_wgs);
        // // CoordConvert::gcj02_to_wgs84(lat_gcj, lon_gcj, lat_wgs, lon_wgs);
        // // lat_wgs = 30.500848;
        // // lon_wgs = 114.152463;


    
    
        // // lingang map
        // const double offset_x = 397972.76; // 偏移量
        // const double offset_y = 3418468.54; // 偏移量

        // // const double offset_x = 225020.63; // 偏移量
        // // const double offset_y = 3381586.6; // 偏移量

        // double utm_easting = sim_x + offset_x;
        // double utm_northing = sim_y + offset_y;

        // int utm_zone = 51; // UTM区号
        // bool is_northern = true; // 是否在北半球
        // double lat_wgs, lon_wgs;
        // double lat_gcj, lon_gcj;
        
        // // CoordConvert::utm_to_latlon(utm_easting, utm_northing, utm_zone, is_northern, lat_gcj, lon_gcj);
        // // CoordConvert::gcj02_to_wgs84(lat_gcj, lon_gcj, lat_wgs, lon_wgs);

        // CoordConvert::utm_to_wgs84(utm_easting, utm_northing, utm_zone, is_northern,lat_wgs, lon_wgs);
    





       // changqingToll
        const double offset_x = 223124.69 - 0; // 偏移量
        const double offset_y = 3389600.88; // 偏移量

        // const double offset_x = 225020.63; // 偏移量
        // const double offset_y = 3381586.6; // 偏移量

        double utm_easting = sim_x + offset_x;
        double utm_northing = sim_y + offset_y;

        int utm_zone = 50; // UTM区号
        bool is_northern = true; // 是否在北半球
        double lat_wgs, lon_wgs;
        double lat_gcj, lon_gcj;

        CoordConvert::utm_to_wgs84(utm_easting, utm_northing, utm_zone, is_northern,lat_wgs, lon_wgs);

       


    // // Just OpenDRIVE map from dongfeng used!  
    // // 20251118 @hujieyi
    //     CoordConvert::CoordTransformer transformer; 
    //     double lon_gcj = gps_data_ptr_->m_gcs_coordinates.longitude;
    //     double lat_gcj = gps_data_ptr_->m_gcs_coordinates.latitude;
    //     auto [lat_wgs, lon_wgs] = transformer.gcj02ToWgs84(lat_gcj, lon_gcj);



    //  以下勿动------------------------------------------------------------------------------


        std::cout << "localization: " << "lat=" << lat_wgs << " lon=" << lon_wgs << std::endl;
        double altitude = gps_data_ptr_->m_gcs_coordinates.altitude;

        // 速度向量NED
        float vel_x = gps_data_ptr_->m_velocity.east;
        float vel_y = gps_data_ptr_->m_velocity.north;
        float vel_z = -gps_data_ptr_->m_velocity.down;

        // ins_pub_
        auto ins_msg = ins_pub_->NewMessage();
        auto ins_builder = ins_msg->MsgBuilder();
        ins_builder.getHeader().getTime().setNanoSec(nano_ts - ins_delta_time_cost);
        ins_builder.getHeader().setSeq(count_);
        ins_builder.getHeader().setFrameId("bynav");
        ins_builder.setActualTimeNs(nano_ts - ins_delta_time_cost + ins_delta_ns);
        ins_builder.setStatus(::senseAD::msg::sensor::SensorQuality::INVALID);
        ins_builder.setStatusInfo("GOOD");

        // 经纬度
        ins_builder.setLongitude(lon_wgs);
        ins_builder.setLatitude(lat_wgs);
        ins_builder.setAltitude(altitude);

        // 姿态和数据
        // ins用的是度deg
        // ins_builder.setRoll(imu_data_ptr_->m_orientation_ned.roll);
        ins_builder.setRoll(roll_rad);

        ins_builder.setPitch(imu_data_ptr_->m_orientation_ned.pitch);
        ins_builder.setYaw(ins_yaw_rad);

        ins_builder.getLinearVelocity().setX(vel_x);
        ins_builder.getLinearVelocity().setY(vel_y);
        ins_builder.getLinearVelocity().setZ(vel_z);

        // 发布
        ins_pub_->Pub(std::move(ins_msg));


        // imu_pub_
        auto imu_msg = imu_pub_->NewMessage();
        auto imu_builder = imu_msg->MsgBuilder();
        imu_builder.getHeader().getTime().setNanoSec(nano_ts + imu_delta_time_cost);
        imu_builder.getHeader().setSeq(count_ / 100);
        imu_builder.getHeader().setFrameId("bynav");
        imu_builder.setActualTimeNs(nano_ts + imu_delta_time_cost + imu_delta_ns);
        imu_builder.setStatus(::senseAD::msg::sensor::SensorQuality::INVALID);
        imu_builder.setStatusInfo("GOOD");
        imu_builder.setAccelX(imu_data_ptr_->m_acceleration.x);
        imu_builder.setAccelY(imu_data_ptr_->m_acceleration.y);
        imu_builder.setAccelZ(imu_data_ptr_->m_acceleration.z);

        imu_builder.setGyroX(imu_data_ptr_->m_angular_velocity.x);
        imu_builder.setGyroY(imu_data_ptr_->m_angular_velocity.y);
        imu_builder.setGyroZ(imu_data_ptr_->m_angular_velocity.z);

        // 发布
        imu_pub_->Pub(std::move(imu_msg));


        // rtk_pub_
        if (count_ % 20 == 0) { // 每20次发布一次RTK数据
            auto rtk_msg = rtk_pub_->NewMessage();
            auto rtk_builder = rtk_msg->MsgBuilder();
            rtk_builder.getHeader().getTime().setNanoSec(nano_ts - delta_transition_time_cost);
            rtk_builder.getHeader().setSeq(count_ / 20);
            rtk_builder.getHeader().setFrameId("bynav");
            rtk_builder.setActualTimeNs(nano_ts - delta_transition_time_cost + rtk_delta_ns);
            rtk_builder.setStatus(::senseAD::msg::sensor::SensorQuality::INVALID);
            rtk_builder.setStatusInfo("RTK_INTEGER");
            
            // heading是弧度
            rtk_builder.setHeading(rtk_heading);
            rtk_builder.setHeadingStdDev(0.01396656); // 示例标准差

            rtk_builder.setPitch(0.0f);
            rtk_builder.setPitchStdDev(0.02947959);   // 示例标准差


            rtk_pub_->Pub(std::move(rtk_msg));
        }

        // gnss_pub_
        if ( count_ != 0  &&  count_ % 100 == 0) { // 每100次发布一次
            auto gnss_msg = gnss_pub_->NewMessage();
            auto gnss_builder = gnss_msg->MsgBuilder();
            gnss_builder.getHeader().getTime().setNanoSec(nano_ts - delta_transition_time_cost);
            gnss_builder.getHeader().setSeq(count_ / 100 -1);
            gnss_builder.getHeader().setFrameId("bynav");
            gnss_builder.setActualTimeNs(nano_ts - delta_transition_time_cost + gnss_delta_ns);
            gnss_builder.setStatus(::senseAD::msg::sensor::SensorQuality::INVALID);
            gnss_builder.setStatusInfo("RTK_INTEGER");

            // 经纬度
            gnss_builder.setLongitude(lon_wgs);
            gnss_builder.setLatitude(lat_wgs);
            gnss_builder.setAltitude(altitude);

            gnss_builder.getPositionStdDev().setX(0.01088881f); // 示例标准差
            gnss_builder.getPositionStdDev().setY(0.01085694f);
            gnss_builder.getPositionStdDev().setZ(0.02683170f);

            gnss_builder.getLinearVelocity().setX(vel_x);
            gnss_builder.getLinearVelocity().setY(vel_y);
            gnss_builder.getLinearVelocity().setZ(vel_z);

            gnss_builder.getLinearVelocityStdDev().setX(0.02f); // 标准差
            gnss_builder.getLinearVelocityStdDev().setY(0.02f);
            gnss_builder.getLinearVelocityStdDev().setZ(0.10f);

            gnss_pub_->Pub(std::move(gnss_msg));
        }

        // ins_to_nav_pub_
        if (count_ % 100 == 0) { // 每100次发布一次
            auto ins_to_nav_msg = ins_to_nav_pub_->NewMessage();
            auto ins_to_nav_builder = ins_to_nav_msg->MsgBuilder();
            ins_to_nav_builder.getHeader().getTime().setNanoSec(nano_ts - delta_transition_time_cost);
            ins_to_nav_builder.getHeader().setSeq(count_ / 100);
            ins_to_nav_builder.getHeader().setFrameId("bynav");
            ins_to_nav_builder.setInsStatus(::senseAD::msg::sensor::INSStatus::VALID);

            // 经纬度
            ins_to_nav_builder.setLongitude(lon_wgs);
            ins_to_nav_builder.setLatitude(lat_wgs);

            // 速度body坐标系aiSim是x轴向前，y轴向左，z轴向上
            ins_to_nav_builder.setForwardVel(vehicle_data_ptr_->m_ego_motion.m_linear_velocity_local.x);
            ins_to_nav_builder.setRightVel(-vehicle_data_ptr_->m_ego_motion.m_linear_velocity_local.y);
            ins_to_nav_builder.setUpVel(vehicle_data_ptr_->m_ego_motion.m_linear_velocity_local.z);

            ins_to_nav_builder.setHeading(heading_deg);
            ins_to_nav_builder.setSatelliteCount(45);
            ins_to_nav_builder.setHdop(1.4f);
            ins_to_nav_builder.setUtcTime(TimestamptoNMEATime(nano_ts - delta_transition_time_cost + ins_to_nav_delta_ns));
            ins_to_nav_builder.setTimestamp(nano_ts - delta_transition_time_cost + ins_to_nav_delta_ns );
            ins_to_nav_builder.setGsv("$GPGSV,3,3,10,21,65,233,44,25,00,000,33,,,,,,,,*7D");


            ins_to_nav_pub_->Pub(std::move(ins_to_nav_msg));
        }

        LOG(INFO) << "finish localization.";

        count_++;
        return true;
    }
}  // namespace components
}  // namespace hil