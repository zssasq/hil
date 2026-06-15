/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <aimotive/simulator/ego_vehicle/i_ego_vehicle.h>

#include <aimotive/simulator/logger/logger.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/sensor_api/sensor_api.h>
#include <aimotive/simulator/sensor_api/i_high_level_vehicle_control.h>
#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/utils/formatters/formatters.h>
#include <aimotive/simulator/sensors/common/interface/detailed_vehicle_engage_mode.h>

#include <aimotive/simengine/core/engine.h>
#include <aimotive/simulator/sensor_api/i_actor.h>
#include <aimotive/simengine/core/asset_manager.h>
#include "aimotive/simengine/core/level.h"
#include <aimotive/simengine/physics/physics.h>
#include <aimotive/simengine/render/immediate_primitives.h>

#include <aimotive/trafficlib/base/i_vehicle.h>

#include <example/sensors/overlay/overlay_sensor.h>

#include <glm/vec2.hpp>

namespace example {
namespace sensors {
namespace overlay {

namespace {
const std::string g_2d_text_layer = "2d_text";
const std::string g_3d_ego_layer = "3d_ego";
}

OverlaySensor::OverlaySensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::OverlayMessage>(
        std::move(name),
        simulation,
        ego_vehicle)
    , m_sensor_api(std::make_unique<aim::sim::SensorAPI>(*simulation, *ego_vehicle))
{
    SIM_DEBUG("Sensor '{}' on vehicle: '{}' created", m_name, m_sensor_api->GetEgoActor().GetName());

    EnableSubscriptions();

    m_serializer->StartListening(m_sensor_api->GetMainInterface());
}

OverlaySensor::~OverlaySensor()
{
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name, m_sensor_api->GetEgoActor().GetName());
}

void OverlaySensor::CheckConfigAndCreateLocals([[maybe_unused]] const interface::InitRequest& req, [[maybe_unused]] interface::InitResponse& resp)
{
    SIM_INFO("Overlay sensor '{}-{}' initialized", m_sensor_api->GetEgoActor().GetName(), m_name);
}

void OverlaySensor::Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx)
{
    s_ctx.m_msg.m_timestamp = ctx.m_simulation_time;
}

OverlaySensor::OverlaySensor()
{
}

void OverlaySensor::Visualize(const std::string& layer, std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const
{
    if (layer == g_2d_text_layer)
    {
        Draw2DTextOverlay(ip);
    }
    else if (layer == g_3d_ego_layer)
    {
        Draw3DEgoOverlay(ip);
    }
}

void OverlaySensor::RegisterOnDebugVisualizer()
{
    auto path_vector = m_sensor_api->GetEgoVisualizePath();
    std::deque<std::string> path{ path_vector.begin(), path_vector.end() };
    RegisterVisualizerLayer(m_name, path);
    path.push_back(m_name);
    RegisterVisualizerLeaf(g_2d_text_layer, path, m_config.visualize);
    RegisterVisualizerLeaf(g_3d_ego_layer, path, m_config.visualize);
}

void OverlaySensor::Draw2DTextOverlay(std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const
{
    ip = std::make_shared<aim::sim::ImmediatePrimitives>(aim::sim::ImmediatePrimitivesType::Unlit_3D_With_Depth_Test);
    const auto font = m_simulation->GetEngine()->GetAssetManager()->GetDefaultFont();
    const auto font_style = m_simulation->GetEngine()->GetAssetManager()->GetDefaultFontStyle();

    std::string debug_text = "<blue>Static actor count: " + std::to_string(m_simulation->GetEngine()->GetPhysicsEngine()->GetNumberOfStaticActors()) + "\n";
    debug_text += "Dynamic actor count: " + std::to_string(m_simulation->GetEngine()->GetPhysicsEngine()->GetNumberOfDynamicActors()) + "\n";

    std::string weather_status = m_simulation->GetEngine()->GetCurrentLevel()->IsAffectedByWeather() ? "true" : "false";
    debug_text += "Level is affected by weather: " + weather_status;

    glm::ivec2 coords(m_config.position.at(0), m_config.position.at(1));
    ip->AddText(*font, *font_style, debug_text, coords, m_config.scale);
}

void OverlaySensor::Draw3DEgoOverlay(std::shared_ptr<aim::sim::ImmediatePrimitives>& ip) const
{
    ip = std::make_shared<aim::sim::ImmediatePrimitives>(aim::sim::ImmediatePrimitivesType::Unlit_3D_With_Depth_Test);
    const auto font = m_simulation->GetEngine()->GetAssetManager()->GetDefaultFont();
    const auto font_style = m_simulation->GetEngine()->GetAssetManager()->GetDefaultFontStyle();

    auto high_level_vehicle = m_sensor_api->GetEgoActor().GetHighLevelVehicle();

    auto speed_vect = high_level_vehicle->GetLinearVelocityGlobal();
    auto ego_pos = m_sensor_api->GetEgoActor().GetGlobalPosition();

    auto speed_mpss = static_cast<float>(glm::length(speed_vect));


    auto lat_enabled = m_ego_vehicle->GetEngageMode().m_lateral.m_enabled;
    auto lon_enabled = m_ego_vehicle->GetEngageMode().m_longitudinal.m_enabled;

    std::string debug_text = (lat_enabled ? std::string("<green>Lateral engaged") : std::string("<red>Lateral disengaged")) + "\n";
    debug_text += (lon_enabled ? std::string("<green>Longitudinal engaged") : std::string("<red>Longitudinal disengaged")) + "\n";
    debug_text += "Speed: " + std::to_string(static_cast<int>(round(speed_mpss * 3.6f))) + " km/h\n";

    ip->AddText(*font, *font_style, debug_text, ego_pos, m_config.scale);
}

}  // namespace overlay
}  // namespace sensors
}  // namespace example
