/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <aimotive/simulator/ego_vehicle/i_ego_vehicle.h>
#include <aimotive/simulator/simulation/i_simulation.h>

#include <aimotive/simulator/logger/logger.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/sensor_api/sensor_api.h>
#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/utils/formatters/formatters.h>
#include <aimotive/simulator/sensors/common/sensor_factory.h>

#include <aimotive/simengine/core/engine.h>
#include <aimotive/simulator/sensor_api/i_actor.h>
#include <aimotive/simengine/render/immediate_primitives.h>
#include <aimotive/simengine/core/asset_manager.h>

#include <example/sensors/visualizer/include/example_visualizer_sensor.h>


extern "C" {
aim::sim::SensorFactory example_visualizer_sensor_factory =
    [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
{ return std::make_unique<example::sensors::visualizer::ExampleVisualizerSensor>(name, simulation, ego_vehicle); };
}

namespace example::sensors::visualizer {

ExampleVisualizerSensor::ExampleVisualizerSensor(
    std::string name,
    aim::sim::simulation::ISimulation* simulation,
    aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::ExampleVisualizerMessage>(
        std::move(name),
        simulation,
        ego_vehicle)
    , m_sensor_api(std::make_unique<aim::sim::SensorAPI>(*simulation, *ego_vehicle))
{
    SIM_INFO("Sensor '{}' on vehicle: '{}' created", m_name, m_sensor_api->GetEgoActor().GetName());

    EnableSubscriptions();

    m_serializer->StartListening(m_sensor_api->GetMainInterface());
}

void ExampleVisualizerSensor::Capture(aim::sim::simulation::StepContext& step_context, [[maybe_unused]] SensorContext& sensor_context)
{
    SIM_INFO("[ExampleVisualizerSensor] time: {}", step_context.m_simulation_time);
}

void ExampleVisualizerSensor::Visualize([[maybe_unused]] const std::string& layer, std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const
{
    ip = std::make_shared<aim::sim::ImmediatePrimitives>(aim::sim::ImmediatePrimitivesType::Unlit_3D_With_Depth_Test);
    const auto font = m_simulation->GetEngine()->GetAssetManager()->GetDefaultFont();
    const auto font_style = m_simulation->GetEngine()->GetAssetManager()->GetDefaultFontStyle();
    const auto ego_speed = m_sensor_api->GetEgoActor().GetLinearVelocity().x;
    glm::ivec2 coords(m_config.position.at(0), m_config.position.at(1));
    const std::string debug_text = std::to_string(ego_speed);
    ip->AddText(*font, *font_style, debug_text, coords, m_config.scale);
}

void ExampleVisualizerSensor::RegisterOnDebugVisualizer()
{
    auto path_vector = m_sensor_api->GetEgoVisualizePath();
    std::deque<std::string> path{ path_vector.begin(), path_vector.end() };
    RegisterVisualizerLayer(m_name, path);
    path.push_back(m_name);
    RegisterVisualizerLeaf("", path);
}

}
