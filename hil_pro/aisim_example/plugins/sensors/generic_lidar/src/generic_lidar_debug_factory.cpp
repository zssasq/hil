/*
 * Generic LiDAR Debug Sensor Factory
 *
 * Registers the Generic LiDAR debug sensor plugin with aiSim.
 *
 * 注意：
 * - Debug/交付共用同一套消息与 Config schema；
 * - 通过 library_name（AcquireSensor）选择加载不同的插件动态库；
 * - Debug 版仅额外启用诊断/环境变量开关，不新增配置字段，避免交付面变复杂。
 */

#include <generic/sensors/lidar/generic_lidar_sensor.h>

#include <aimotive/simulator/sensors/common/i_sensor.h>
#include <aimotive/simulator/sensors/common/sensor_factory.h>
#include <aimotive/simulator/ego_vehicle/i_ego_vehicle.h>
#include <aimotive/simulator/simulation/i_simulation.h>

extern "C" {
aim::sim::SensorFactory generic_sensors_lidar_debug_factory =
    [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
{ return std::make_unique<generic::sensors::lidar::GenericLidarSensor>(name, simulation, ego_vehicle); };
}
