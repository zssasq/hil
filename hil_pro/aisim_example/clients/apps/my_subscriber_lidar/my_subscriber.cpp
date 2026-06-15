/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use
is governed by the express license under which they were provided to you
("License"), either under End User License Agreement, or Software License
Agreement for the use of aiSim as the case may be.
*/
#include <glog/logging.h>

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

// #include <example/sensors/minimal_radar/interface/minimal_radar_messages.h>
// #include <example/sensors/minimal_radar/interface/minimal_radar_sensor_proxy.h>

// #include <example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_proxy.h>

#include <runner_application.h>

#include <iostream>
#include <fstream>
#include <cassert>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <cstring>

#include <iomanip>  // 用于 std::setw 和 std::setfill
#include "lidar_client.h"

namespace assli = aim::sim::sensors::lidar::interface;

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

    std::unique_ptr<LidarClient> m_lidar_client{nullptr};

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
        // std::cout << "My runner: PreStep called" << std::endl;
    }

    /// @brief Executed after the simulation steps
    void PostStep() override {
        // std::cout << "My runner: PostStep called" << std::endl;
    }

    /// @brief Initializes the sensor library name to sensor enum map
    void Initialize() {
        // m_sensor_lib_name_to_sensor_enum_map["sensors_camera"] = Camera;
        // m_sensor_lib_name_to_sensor_enum_map["isp_sensor"] = Isp;
        // m_sensor_lib_name_to_sensor_enum_map["imu_sensor"] = Imu;
        // m_sensor_lib_name_to_sensor_enum_map["gps_sensor"] = Gps;
        // m_sensor_lib_name_to_sensor_enum_map["fusion"] = Fusion;
        // m_sensor_lib_name_to_sensor_enum_map["fusion_lane"] = FusionLane;
        // m_sensor_lib_name_to_sensor_enum_map["vehicle_sensor"] = Vehicle;
        m_sensor_lib_name_to_sensor_enum_map["lidar_sensor"]  = Lidar;
        m_sensor_lib_name_to_sensor_enum_map["lidar_sensor2"] = Lidar;
        // m_sensor_lib_name_to_sensor_enum_map["radar_sensor"] = Radar;
        // m_sensor_lib_name_to_sensor_enum_map["ultrasonic_sensor"] =
        // Ultrasonic;
        // m_sensor_lib_name_to_sensor_enum_map["occupancy_grid_sensor"] =
        // OccupancyGrid;
        // m_sensor_lib_name_to_sensor_enum_map["parking_slot_sensor"] =
        // ParkingSlot; m_sensor_lib_name_to_sensor_enum_map["clock_sensor"] =
        // Clock; m_sensor_lib_name_to_sensor_enum_map["minimal_radar_sensor"] =
        // MinimalRadar;
        // m_sensor_lib_name_to_sensor_enum_map["osi_ground_truth_example"] =
        // ExampleOsiGT;
        // m_sensor_lib_name_to_sensor_enum_map["osi_ground_truth_sensor"] =
        // OsiGT;
        LidarClientConfig config;
        config.ip         = "10.151.30.130";
        config.port       = 2368;
        config.param_file = "data/extra_config/lidar_params.csv";
        m_lidar_client    = std::make_unique<LidarClient>(config);
        m_lidar_client->Start();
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
                case Lidar:
                    // LOG(INFO) << "frame start";

                    std::cout
                        << "Subscribing to Lidar sensor: " << sensor.m_name
                        << std::endl;

                    uptr = std::make_unique<assli::LidarSensorProxy>(*m_ego,
                        sensor.m_name,
                        [=](auto msg) { m_lidar_client->Push(msg); });

                    m_sensors[sensor.m_name] = std::move(uptr);
                    break;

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
    runner.Run();

    // return runner.Run();
    return 0;
}
