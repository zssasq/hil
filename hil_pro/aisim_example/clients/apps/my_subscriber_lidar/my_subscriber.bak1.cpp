/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use
is governed by the express license under which they were provided to you
("License"), either under End User License Agreement, or Software License
Agreement for the use of aiSim as the case may be.
*/

#include <aimotive/simulator/viewport_camera/interface/viewport_camera_proxy.h>
#include <aimotive/simulator/sensors/camera/interface/camera_sensor_proxy.h>
#include <aimotive/simulator/sensors/clock/interface/clock_sensor_proxy.h>
#include <aimotive/simulator/sensors/fusion/interface/fusion_sensor_proxy.h>
#include <aimotive/simulator/sensors/fusion_lane/interface/fusion_lane_sensor_proxy.h>
#include <aimotive/simulator/sensors/gps/interface/gps_sensor_proxy.h>
#include <aimotive/simulator/sensors/imu/interface/imu_sensor_proxy.h>
#include <aimotive/simulator/sensors/isp/interface/isp_sensor_proxy.h>
#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_proxy.h>
#include <aimotive/simulator/sensors/occupancy_grid/interface/occupancy_grid_sensor_proxy.h>
#include <aimotive/simulator/sensors/parking_slot/interface/parking_slot_sensor_proxy.h>
#include <aimotive/simulator/sensors/radar/interface/radar_sensor_proxy.h>
#include <aimotive/simulator/sensors/scenario_state/interface/scenario_state_sensor_proxy.h>
#include <aimotive/simulator/sensors/ultrasonic/interface/ultrasonic_sensor_proxy.h>
#include <aimotive/simulator/sensors/vehicle/interface/vehicle_sensor_proxy.h>
#include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h>

#include <example/sensors/minimal_radar/interface/minimal_radar_messages.h>
#include <example/sensors/minimal_radar/interface/minimal_radar_sensor_proxy.h>

#include <example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_proxy.h>

#include <runner_application.h>

#include <iostream>

/// @brief Example of a custom sensor subscriber implementation which connects
/// to the simulator, runs the simulation and subscribes to sensors
class MySensorSubscriber
    : public ::aim::sim::runner_application::RunnerApplication {
 public:
    using RunnerApplication::RunnerApplication;

 private:
    /// @brief Sensor types
    enum SensorEnum {
        NotDefined,
        Camera,
        Isp,
        Imu,
        Gps,
        Fusion,
        FusionLane,
        Vehicle,
        Lidar,
        Radar,
        Ultrasonic,
        OccupancyGrid,
        ParkingSlot,
        Clock,
        MinimalRadar,
        ExampleOsiGT,
        OsiGT
    };
    std::map<std::string,
        std::unique_ptr<aim::sim::sensors::common::interface::ISensor>>
        m_sensors;  ///< Configured sensors
    std::map<std::string, SensorEnum>
        m_sensor_lib_name_to_sensor_enum_map;  ///< Sensor library name to
                                               ///< sensor enum map

    /// @brief Executed before the simulation starts
    void PreStart() override {
        std::cout << "My runner: PreStart called" << std::endl;
        Initialize();
        SubscribeToSensors();
    }

    /// @brief Executed after the simulation starts
    void PostStart() override {
        std::cout << "My runner: PostStart called" << std::endl;
    }

    /// @brief Executed before the simulation steps
    void PreStep() override {
        std::cout << "My runner: PreStep called" << std::endl;
    }

    /// @brief Executed after the simulation steps
    void PostStep() override {
        std::cout << "My runner: PostStep called" << std::endl;
    }

    /// @brief Initializes the sensor library name to sensor enum map
    void Initialize() {
        m_sensor_lib_name_to_sensor_enum_map["sensors_camera"]    = Camera;
        m_sensor_lib_name_to_sensor_enum_map["isp_sensor"]        = Isp;
        m_sensor_lib_name_to_sensor_enum_map["imu_sensor"]        = Imu;
        m_sensor_lib_name_to_sensor_enum_map["gps_sensor"]        = Gps;
        m_sensor_lib_name_to_sensor_enum_map["fusion"]            = Fusion;
        m_sensor_lib_name_to_sensor_enum_map["fusion_lane"]       = FusionLane;
        m_sensor_lib_name_to_sensor_enum_map["vehicle_sensor"]    = Vehicle;
        m_sensor_lib_name_to_sensor_enum_map["lidar_sensor"]      = Lidar;
        m_sensor_lib_name_to_sensor_enum_map["radar_sensor"]      = Radar;
        m_sensor_lib_name_to_sensor_enum_map["ultrasonic_sensor"] = Ultrasonic;
        m_sensor_lib_name_to_sensor_enum_map["occupancy_grid_sensor"] =
            OccupancyGrid;
        m_sensor_lib_name_to_sensor_enum_map["parking_slot_sensor"] =
            ParkingSlot;
        m_sensor_lib_name_to_sensor_enum_map["clock_sensor"] = Clock;
        m_sensor_lib_name_to_sensor_enum_map["minimal_radar_sensor"] =
            MinimalRadar;
        m_sensor_lib_name_to_sensor_enum_map["osi_ground_truth_example"] =
            ExampleOsiGT;
        m_sensor_lib_name_to_sensor_enum_map["osi_ground_truth_sensor"] = OsiGT;
    }

    /// @brief Subscribes to the sensors configured by the
    /// ConfiguratorApplication
    void SubscribeToSensors() {
        std::cout << "Sensors:" << std::endl;
        auto sensor_descriptions = m_ego->GetSensorInfo();
        for (const auto& sensor : sensor_descriptions) {
            std::unique_ptr<aim::sim::sensors::common::interface::ISensor> uptr;
            std::cout << sensor.m_name << " " << sensor.m_library_name
                      << std::endl;
            switch (
                m_sensor_lib_name_to_sensor_enum_map[sensor.m_library_name]) {
                case Camera:
                    std::cout
                        << "Subscribing to Camera sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::camera::
                            interface::CameraSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::visit(
                                [&](auto&& msg) {
                                    std::cout << "Sensor name: " << msg.m_name
                                              << std::endl;
                                    std::cout << "\tTimestamp: "
                                              << std::chrono::duration_cast<
                                                     std::chrono::microseconds>(
                                                     msg.m_timestamp)
                                                     .count()
                                              << " ms" << std::endl;
                                    if constexpr (
                                        std::is_same_v<
                                            std::decay_t<decltype(msg)>,
                                            aim::sim::sensors::camera::
                                                interface::ColorImageMessage>) {
                                        std::cout
                                            << "\tCamera color image type: "
                                            << msg.m_color_image.m_image_type
                                            << std::endl;
                                    }
                                },
                                msg);
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Isp:
                    std::cout << "Subscribing to ISP sensor: " << sensor.m_name
                              << std::endl;
                    uptr = std::make_unique<
                        aim::sim::sensors::isp::interface::IspSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tColor image type: "
                                      << msg.m_color_image->m_image_type
                                      << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Imu:
                    std::cout << "Subscribing to IMU sensor: " << sensor.m_name
                              << std::endl;
                    uptr = std::make_unique<
                        aim::sim::sensors::imu::interface::ImuSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tAcceleration" << std::endl;
                            std::cout << "\t\tX: " << msg.m_acceleration.x
                                      << std::endl;
                            std::cout << "\t\tY: " << msg.m_acceleration.y
                                      << std::endl;
                            std::cout << "\t\tZ: " << msg.m_acceleration.z
                                      << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Gps:
                    std::cout << "Subscribing to GPS sensor: " << sensor.m_name
                              << std::endl;
                    uptr = std::make_unique<
                        aim::sim::sensors::gps::interface::GpsSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout
                                << "\tGeographic coordinate system coordinates"
                                << std::endl;
                            std::cout << "\t\tLongitude: "
                                      << msg.m_gcs_coordinates.longitude
                                      << std::endl;
                            std::cout << "\t\tLatitude: "
                                      << msg.m_gcs_coordinates.latitude
                                      << std::endl;
                            std::cout << "\t\tAltitude: "
                                      << msg.m_gcs_coordinates.altitude
                                      << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Fusion:
                    std::cout
                        << "Subscribing to Fusion sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::fusion::
                            interface::FusionSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout
                                << "\tCurrent speed: " << msg.m_current_speed
                                << " m/s" << std::endl;
                            std::cout << "\tLanemark distances" << std::endl;
                            std::cout << "\t\tDistance between front left rim "
                                         "and left lane mark: "
                                      << msg.m_lanemark_distances.m_left
                                      << " m " << std::endl;
                            std::cout << "\t\tDistance between front right rim "
                                         "and right lane mark: "
                                      << msg.m_lanemark_distances.m_right
                                      << " m" << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case FusionLane:
                    std::cout << "Subscribing to Fusion lane sensor: "
                              << sensor.m_name << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::fusion_lane::
                            interface::FusionLaneSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tNumber of fusion lanes detected: "
                                      << msg.m_lanes.size() << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Vehicle:
                    std::cout
                        << "Subscribing to Vehicle sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::vehicle::
                            interface::VehicleSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tVehicle state" << std::endl;
                            std::cout << "\t\tVehicle speed: "
                                      << msg.m_vehicle_state.m_vehicle_speed_mps
                                      << " m/s" << std::endl;
                            std::cout << "\t\tYaw rate of the vehicle: "
                                      << msg.m_vehicle_state.m_yaw_rate_rps
                                      << " rad/s" << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Lidar:
                    std::cout
                        << "Subscribing to Lidar sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<
                        aim::sim::sensors::lidar::interface::LidarSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tNumber of detected objects: "
                                      << msg.m_detected_objects.size()
                                      << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Radar:
                    std::cout
                        << "Subscribing to Radar sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<
                        aim::sim::sensors::radar::interface::RadarSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tNumber of detected objects: "
                                      << msg.m_objects.size() << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Ultrasonic:
                    std::cout
                        << "Subscribing to Ultrasonic sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::ultrasonic::
                            interface::UltrasonicSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tDistance between nearest obstacle "
                                         "and sensor: "
                                      << msg.m_object_distance << " m"
                                      << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case OccupancyGrid:
                    std::cout << "Subscribing to Occupancy Grid sensor: "
                              << sensor.m_name << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::occupancy_grid::
                            interface::OccupancyGridSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tMaximum cell index in x (sensor "
                                         "forward) direction: "
                                      << msg.m_max_x_idx << std::endl;
                            std::cout << "\tMaximum cell index in y (sensor "
                                         "left) direction: "
                                      << msg.m_max_y_idx << std::endl;
                            std::cout << "\tMinimum cell index in x (sensor "
                                         "forward) direction: "
                                      << msg.m_min_x_idx << std::endl;
                            std::cout << "\tMinimum cell index in y (sensor "
                                         "left) direction: "
                                      << msg.m_min_y_idx << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case ParkingSlot:
                    std::cout << "Subscribing to Parking Slot sensor: "
                              << sensor.m_name << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::parking_slot::
                            interface::ParkingSlotSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tNumber of parking slot detections: "
                                      << msg.m_slots.size() << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case Clock:
                    std::cout
                        << "Subscribing to Clock sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<
                        aim::sim::sensors::clock::interface::ClockSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tGps time stamp of the message: "
                                      << msg.m_gps_timestamp << " ms"
                                      << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case MinimalRadar:
                    std::cout << "Subscribing to Minimal Radar sensor: "
                              << sensor.m_name << std::endl;
                    uptr = std::make_unique<example::sensors::minimal_radar::
                            interface::MinimalRadarSensorProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tTimestamp: "
                                      << std::chrono::duration_cast<
                                             std::chrono::microseconds>(
                                             msg.m_timestamp)
                                             .count()
                                      << " ms" << std::endl;
                            std::cout << "\tNumber of detected objects: "
                                      << msg.m_targets.size() << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case ExampleOsiGT:
                    std::cout
                        << "Subscribing to OSI::GT sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<example::sensors::osi_ground_truth::
                            interface::OSIGroundTruthProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tProcessing OSI::GT sensor message"
                                      << std::endl;
                            // std::cout << '\t' + msg.m_gt << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

                case OsiGT:
                    std::cout
                        << "Subscribing to OSI::GT sensor: " << sensor.m_name
                        << std::endl;
                    uptr = std::make_unique<aim::sim::sensors::
                            osi_ground_truth::interface::OSIGroundTruthProxy>(
                        *m_ego, sensor.m_name, [=](auto msg) {
                            std::cout << "Sensor name: " << msg.m_name
                                      << std::endl;
                            std::cout << "\tProcessing OSI::GT sensor message"
                                      << std::endl;
                            std::cout << msg.m_gt << std::endl;
                        });
                    m_sensors[sensor.m_name] = std::move(uptr);

                case NotDefined:
                    break;
            }
        }
    }
};

int main(int argc, char** argv) {
    std::cout << "Toolchain version: " << EXAMPLE_TOOLCHAIN_VERSION
              << std::endl;

    MySensorSubscriber runner{argc, argv};
    return runner.Run();
}
