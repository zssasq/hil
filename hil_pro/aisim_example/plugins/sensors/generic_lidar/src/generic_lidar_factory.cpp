/*
 * Generic LiDAR Sensor Factory
 *
 * Registers the Generic LiDAR sensor plugin with aiSim.
 */

#include <generic/sensors/lidar/generic_lidar_sensor.h>

#include <aimotive/simulator/sensors/common/i_sensor.h>
#include <aimotive/simulator/sensors/common/sensor_factory.h>
#include <aimotive/simulator/ego_vehicle/i_ego_vehicle.h>
#include <aimotive/simulator/simulation/i_simulation.h>

extern "C" {
aim::sim::SensorFactory generic_sensors_lidar_factory =
    [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
{ return std::make_unique<generic::sensors::lidar::GenericLidarSensor>(name, simulation, ego_vehicle); };
}
