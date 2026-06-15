/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/arbitration/minimal_arbitration/interface/minimal_arbitration_proxy.h>
#include <example/driving/minimal_driving/interface/minimal_driving_proxy.h>
// #include <example/sensors/simple_camera/interface/simple_camera_sensor_proxy.h>
// #include <example/sensors/custom_lidar/interface/custom_lidar_sensor_proxy.h>
// #include <example/sensors/minimal_radar/interface/minimal_radar_messages.h>
// #include <example/sensors/minimal_radar/interface/minimal_radar_sensor_proxy.h>
// #include <example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_messages.h>
// #include <example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_proxy.h>
#include <example/sensors/overlay/interface/overlay_sensor_proxy.h>
#include <example/sensors/async_camera_rscl/interface/async_camera_sensor_proxy.h>
#include <example/sensors/async_camera_zmq/interface/async_camera_sensor_proxy.h>

#include <configurator_application.h>
#include <file_utils.h>
#include <sensor_config.h>

/// @brief Configurator for the minimal driving plugin
class DrivingConfigurator : public aim::sim::ISensorConfigurator
{
public:
    /// @brief Constructs the plugin configurator
    DrivingConfigurator(const std::string& sensor_type_name)
        : m_sensor_type_name(sensor_type_name)
    {
    }

    /// @brief Returns the sensor type name
    /// @return Sensor type name
    std::string_view GetSensorTypeName() const override
    {
        return m_sensor_type_name;
    }

    /// @brief Imports the configuration from a json config
    void ImportConfigFrom(const nlohmann::json& json_config) override
    {
        from_json(json_config, m_config);
    }

    /// @brief Creates the sensor
    /// @param ego The ego vehicle, where the sensor will be attached
    /// @param name Sensor name
    void CreateSensor(aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego, const std::string& name) const override
    {
        [[maybe_unused]] auto tmp = std::make_unique<example::driving::minimal_driving::interface::MinimalDrivingProxy>(ego, name, m_config);
    }

protected:
    std::string m_sensor_type_name;                                 ///< Sensor type name
    example::driving::minimal_driving::interface::Config m_config;  ///< Sensor configuration
};

// /// @brief Configurator for the minimal radar sensor
// class MinimalRadarConfigurator : public aim::sim::ISensorConfigurator
// {
// public:
//     /// @brief Constructs the sensor configurator
//     MinimalRadarConfigurator(const std::string& sensor_type_name)
//         : m_sensor_type_name(sensor_type_name)
//     {
//     }

//     /// @brief Returns the sensor type name
//     /// @return Sensor type name
//     std::string_view GetSensorTypeName() const override
//     {
//         return m_sensor_type_name;
//     }

//     /// @brief Imports the configuration from a json config
//     /// @param json_config The json configuration
//     void ImportConfigFrom(const nlohmann::json& json_config) override
//     {
//         m_config = aim::sim::schemas::FromJson<example::sensors::minimal_radar::interface::Config>(json_config);

//         ReadClientSideShaderSource("../data/shaders/radar_rchit.glsl");
//     }

//     /// @brief Reads the client side shader source
//     /// @param file_name The file name
//     void ReadClientSideShaderSource(std::string_view file_name)
//     {
//         m_config.raytrace_config.closest_hit_shader_source = file_system::ReadFileAsString(file_name);
//     }

//     /// @brief Creates the sensor
//     /// @param ego The ego vehicle, where the sensor will be attached
//     /// @param name Sensor name
//     void CreateSensor(aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego, const std::string& name) const override
//     {
//         [[maybe_unused]] auto tmp = std::make_unique<example::sensors::minimal_radar::interface::MinimalRadarSensorProxy>(
//             ego, name, [](auto) {}, m_config);
//     }

// protected:
//     std::string m_sensor_type_name;                               ///< Sensor type name
//     example::sensors::minimal_radar::interface::Config m_config;  ///< Sensor configuration
// };

/// @brief Configurator for the minimal arbitration plugin
class MinimalArbitrationConfigurator : public aim::sim::ISensorConfigurator
{
public:
    /// @brief Constructs the plugin configurator
    /// @param sensor_type_name The sensor type name
    MinimalArbitrationConfigurator(const std::string& sensor_type_name)
        : m_sensor_type_name(sensor_type_name)
    {
    }

    /// @brief Returns the sensor type name
    /// @return Sensor type name
    std::string_view GetSensorTypeName() const override
    {
        return m_sensor_type_name;
    }

    /// @brief Imports the configuration from a json config
    /// @param json_config The json configuration
    void ImportConfigFrom(const nlohmann::json&) override
    {
    }

    /// @brief Creates the sensor
    /// @param ego The ego vehicle, where the sensor will be attached
    /// @param name Sensor name
    void CreateSensor(aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego, const std::string& name) const override
    {
        [[maybe_unused]] auto tmp = std::make_unique<example::arbitration::minimal_arbitration::interface::MinimalArbitrationProxy>(ego, name);
    }

protected:
    std::string m_sensor_type_name;  ///< Sensor type name
};

/// @brief Configurator for the overlay sensor
class OverlaySensorConfigurator : public aim::sim::ISensorConfigurator
{
public:
    /// @brief Constructs the sensor configurator
    /// @param sensor_type_name The sensor type name
    OverlaySensorConfigurator(const std::string& sensor_type_name)
        : m_sensor_type_name(sensor_type_name)
    {
    }

    /// @brief Returns the sensor type name
    std::string_view GetSensorTypeName() const override
    {
        return m_sensor_type_name;
    }

    /// @brief Imports the configuration from a json config
    void ImportConfigFrom(const nlohmann::json& json_config) override
    {
        m_config = aim::sim::schemas::FromJson<example::sensors::overlay::interface::Config>(json_config);
    }

    /// @brief Creates the sensor
    /// @param ego The ego vehicle, where the sensor will be attached
    /// @param name Sensor name
    void CreateSensor(aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego, const std::string& name) const override
    {
        [[maybe_unused]] auto tmp = std::make_unique<example::sensors::overlay::interface::OverlaySensorProxy>(
            ego, name, [](auto) {}, m_config);
    }

protected:
    std::string m_sensor_type_name;                         ///< Sensor type name
    example::sensors::overlay::interface::Config m_config;  ///< Sensor configuration
};

/// @brief Configurator for the OSI ground truth sensor
// class OsiGTConfigurator : public aim::sim::ISensorConfigurator
// {
// public:
//     /// @brief Constructs the sensor configurator
//     OsiGTConfigurator(const std::string& sensor_type_name)
//         : m_sensor_type_name(sensor_type_name)
//     {
//     }

//     /// @brief Returns the sensor type name
//     /// @return Sensor type name
//     std::string_view GetSensorTypeName() const override
//     {
//         return m_sensor_type_name;
//     }

//     /// @brief Imports the configuration from a json config
//     /// @param json_config The json configuration
//     void ImportConfigFrom(const nlohmann::json& json_config) override
//     {
//         m_config = aim::sim::schemas::FromJson<example::sensors::osi_ground_truth::interface::Config>(json_config);
//     }

//     /// @brief Creates the sensor
//     /// @param ego The ego vehicle, where the sensor will be attached
//     /// @param name Sensor name
//     void CreateSensor(aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego, const std::string& name) const override
//     {
//         auto tmp [[maybe_unused]] = std::make_unique<example::sensors::osi_ground_truth::interface::OSIGroundTruthProxy>(
//             ego, name, [](auto) {}, m_config);
//     }

// protected:
//     std::string m_sensor_type_name;                                  ///< Sensor type name
//     example::sensors::osi_ground_truth::interface::Config m_config;  ///< Sensor configuration
// };


int main(int argc, char** argv)
{
    aim::sim::configurator_application::ConfiguratorApplication app(argc, argv);

    // // The following "sensor_type_name" string arguments should match the "sensor_type" values in sensor_config json files
    // app.SetConfiguratorCreatorForAimLikeSensorWithSchema<example::sensors::simple_camera::interface::SimpleCameraSensorProxy>("camera_sensor");
    // app.SetConfiguratorCreatorForAimLikeSensorWithSchema<example::sensors::custom_lidar::interface::CustomLidarSensorProxy>("custom_lidar");

    app.SetConfiguratorCreatorForAimLikeSensorWithSchema<example::sensors::async_camera_rscl::interface::AsyncCameraSensorProxy>("camera_rscl");
    app.SetConfiguratorCreatorForAimLikeSensorWithSchema<example::sensors::async_camera_zmq::interface::AsyncCameraSensorProxy>("camera_zmq");


    app.GetSensorTypeManager().SetConfiguratorCreator("minimal_driving", [=]() { return std::make_unique<DrivingConfigurator>("minimal_driving"); });

    app.GetSensorTypeManager().SetConfiguratorCreator(
        "minimal_arbitration", [=]() { return std::make_unique<MinimalArbitrationConfigurator>("minimal_arbitration"); });

    // app.GetSensorTypeManager().SetConfiguratorCreator("minimal_radar", [=]() { return std::make_unique<MinimalRadarConfigurator>("minimal_radar"); });

    // app.GetSensorTypeManager().SetConfiguratorCreator(
    //     "osi_ground_truth_example", [=]() { return std::make_unique<OsiGTConfigurator>("osi_ground_truth_example"); });

    app.GetSensorTypeManager().SetConfiguratorCreator("overlay_sensor", [=]() { return std::make_unique<OverlaySensorConfigurator>("overlay_sensor"); });

    return app.Run();
}
