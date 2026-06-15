/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <aimotive/simulator/sensors/gps/interface/gps_sensor_proxy.h>

#include <monitor_application.h>


/// @brief Example of a custom sensor monitor implementation (needed only for sensor proxys that has a different interface than the AimSim sensor proxies).
class MySensorMonitor : public aim::sim::monitor_application::ISensorMonitor
{
public:
    /// @brief Constructor
    /// @param ego Ego vehicle proxy
    /// @param sensor_name Sensor name
    MySensorMonitor(aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego [[maybe_unused]], const std::string& sensor_name [[maybe_unused]])
    {
    }

    /// @brief Fetches the sensor config and returns it as a string
    /// @return Sensor config as a string
    std::string FormatConfig() override
    {
        // TODO Fetch data from my custom sensor
        return "Config received from my sensor";
    }

    /// @brief Fetches the sensor subscription count and returns it as a string
    /// @return Sensor subscription count as a string
    std::string FormatSubscriptionCount() override
    {
        // TODO Fetch data from my custom sensor
        return "Subscription count received from my sensor";
    }
};


int main(int argc, char** argv)
{
    aim::sim::monitor_application::MonitorApplication app{ argc, argv };

    // Example: add/change SensorMonitor to be created for a sensor library that has AimSim proxy like interface
    // (monitors for AimSim`s sensor libraries are set by default, this example overwrites it with the same value)
    app.SetSensorMonitorCreatorForAimLikeSensorType<aim::sim::sensors::gps::interface::GpsSensorProxy>();

    // Example: add/change SensorMonitor to be created for a sensor library that has a custom proxy interface
    app.SetSensorMonitorCreator(
        "my_sensor_lib", [](aim::sim::ego_vehicle::interface::EgoVehicleProxy& ego, const std::string& sensor_name)
        { return std::make_unique<MySensorMonitor>(ego, sensor_name); });

    return app.Run();
}
