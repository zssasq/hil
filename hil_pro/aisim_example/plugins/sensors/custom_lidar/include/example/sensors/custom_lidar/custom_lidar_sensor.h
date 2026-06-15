/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/sensors/common/sensor_component_base.h>
#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_messages.h>

#include <aimotive/simulator/network/interface/binary_serializer.h>
#include <aimotive/simulator/network/interface/init_synchronizer.h>

#include <aimotive/simulator/simulation/step_context.h>

#include <aimotive/simulator/sensor_api/i_sensor_api.h>

#include <aimotive/simulator/resources/lidar/raytracer/lidar_raytracer_base.h>

#include <aimotive/simulator/sensors/common/detected_object_map.h>
#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_messages.h>

namespace aim::sim {

namespace simulation {
class ISimulation;
}

namespace ego_vehicle {
class IEgoVehicle;
}

}

namespace example::sensors::custom_lidar {

///
/// @brief
///     Example code for extending the lidar sensor with custom data from the raytracer
///
/// @details
///     This is an example code that shows how the custom lidar data can be retrieved from the raytracer.
///     This class derives from LidarSensor, but that is not a recommended way, how an existing sensor should be extended. It is used only for demonstration purposes.
///
class CustomLidarSensor : public aim::sim::sensors::common::AsyncInitSensor<
                              aim::sim::sensors::lidar::interface::InitRequest,
                              aim::sim::sensors::lidar::interface::GetConfigRequest,
                              aim::sim::sensors::lidar::interface::LidarMessage>
{
    struct CustomData
    {
        uint32_t custom_segmentation_id;
        float intensity;
    };

public:
    ///
    /// @brief
    ///     Constructor
    ///
    /// @param [in] name Name of the sensor.
    /// @param [in] simulation Interface for accessing simulation level functions.
    /// @param [in] ego_vehicle Interface for accessing ego-vehicle functions.
    ///
    CustomLidarSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~CustomLidarSensor() override;

    void Start() override;

protected:
    void CheckConfigAndCreateLocals(const aim::sim::sensors::lidar::interface::InitRequest& req, aim::sim::sensors::lidar::interface::InitResponse& resp)
        override;
    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;

    void CreateRaytracer();

    bool IsOnOutage() const;

    void Visualize(const std::string& layer, std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const override;
    void RegisterOnDebugVisualizer() override;
    void HandleVisualizationEnabledChanged();

protected:
    std::unique_ptr<aim::sim::ISensorAPI> m_sensor_api;
    bool m_reject_zero_distance_points = true;

    std::optional<aim::sim::sensors::lidar::interface::OutageData> m_outage_data;

    std::vector<uint16_t> m_segmentation_ids;
    bool m_detailed_instanced_meshes = false;

    std::optional<aim::sim::resources::lidar::config::interface::LidarVisualizationConfig> m_visualization_config;
    std::unique_ptr<aim::sim::raytracers::lidar::ILidarRaytracer> m_raytracer;
    std::unique_ptr<aim::sim::sensors::common::DetectedObjectMap> m_detected_object_map;

    std::chrono::system_clock::time_point m_sensor_time_start_point;
};
}  // namespace aim::sim::sensors::custom_lidar
