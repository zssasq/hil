#include <example/sensors/my_camera/my_camera_sensor.h>

#include <aimotive/simulator/sensors/common/i_sensor.h>
#include <aimotive/simulator/sensors/common/sensor_factory.h>

#include <aimotive/simulator/ego_vehicle/i_ego_vehicle.h>
#include <aimotive/simulator/simulation/i_simulation.h>

extern "C"{
aim::sim::SensorFactory udp_communication_sensors_my_camera_factory = 
      [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle) {
        return std::make_unique<example::sensors::my_camera::MyCameraSensor>(name, simulation, ego_vehicle);
    };
}
