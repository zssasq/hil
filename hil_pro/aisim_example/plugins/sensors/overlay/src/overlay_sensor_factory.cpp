/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <aimotive/simulator/sensors/common/i_sensor.h>
#include <aimotive/simulator/sensors/common/sensor_factory.h>

#include <example/sensors/overlay/overlay_sensor.h>


extern "C" {
aim::sim::SensorFactory overlay_sensor_factory =
    [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
{ return std::make_unique<example::sensors::overlay::OverlaySensor>(name, simulation, ego_vehicle); };
}