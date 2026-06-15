/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <external_scenario_application.h>

#include "replay_scenario.h"

namespace aim::sim::external_scenario_application {

/// @brief Callback container for the ExternalScenarioActorPlacement external scenario
class ExternalScenarioActorPlacementContainer : public CallbackContainerBase
{
public:
    /// @brief Constructor for the ExternalScenarioActorPlacementContainer
    ExternalScenarioActorPlacementContainer()
        : m_scenario_info(ReconstructScenario(std::string(s_scenario_log_path_without_trailer)))
    {
    }

    /// @brief Returns the InitFunction of the callback container
    /// @return InitFunction which is called when the external scenario is initialized
    InitCallback GetInitCallback() override final
    {
        return std::bind(&ExternalScenarioActorPlacementContainer::Init, this, std::placeholders::_1);
    }

    /// @brief Returns the StartFunction of the callback container
    /// @return StartFunction which is called when the Start function is called on a simulation object
    StartCallback GetStartCallback() override final
    {
        return std::bind(&ExternalScenarioActorPlacementContainer::Start, this, std::placeholders::_1, std::placeholders::_2);
    }

    /// @brief Returns the DriveFunction of the callback container
    /// @return DriveFunction which is called in each Step before the world update
    DriveCallback GetDriveCallback() override final
    {
        return std::bind(&ExternalScenarioActorPlacementContainer::Drive, this, std::placeholders::_1, std::placeholders::_2);
    }


private:
    ScenarioInfo m_scenario_info;        ///< Scenario info
    size_t m_step_counter = 0;           ///< Current step of the external scenario
    int m_ego_id = -1;                   ///< Ego vehicle id
    std::vector<std::string> m_objects;  ///< List of objects in the scenario

    /// @brief Initializes the external scenario
    /// @param external_scenario The external scenario object
    void Init(ExternalScenarioApplication& external_scenario)
    {
        auto& external_scenario_proxy = external_scenario.GetExternalScenario();
        // Random values for test purposes
        api::float3 velocity{ 1.f, 1.f, 1.f };              // Test velocity value
        api::float3 angular_velocity{ 2.f, 2.f, 2.f };      // Test angular velocity value
        api::float3 acceleration{ 3.f, 3.f, 3.f };          // Test acceleration value
        api::float3 angular_acceleration{ 4.f, 4.f, 4.f };  // Test angular acceleration value

        auto& start_step = m_scenario_info.steps[0];
        // You need to create templates for exo vehicles first:
        for (const auto& vehicle_info : m_scenario_info.vehicle_info)
        {
            if (!vehicle_info.is_ego)
            {
                scenarios::external::interface::ExternalScenarioProxy::VehicleTemplate vehicle_template;


                vehicle_template = external_scenario_proxy.PrepareVehicle(*vehicle_info.type, vehicle_info.subset);
                // Set start location & rotation
                auto it = std::find_if(
                    start_step.vehicles.begin(), start_step.vehicles.end(),
                    [&vehicle_info](StepObjectParams& vehicle_in_step) { return vehicle_in_step.id == vehicle_info.vehicle_id; });
                api::float3 start_location = { it->position_x, it->position_y, it->position_z };
                api::rotation_ypr start_rotation = { api::degrees(it->orientation_yaw), api::degrees(it->orientation_pitch),
                                                     api::degrees(it->orientation_roll) };

                // And add it through the scenario API
                scenarios::external::interface::ActorState actor_state{ start_location,   start_rotation, velocity,
                                                                        angular_velocity, acceleration,   angular_acceleration };
            }
        }

        // We can query the available actor templates
        auto available_actors = external_scenario.GetSimulation().GetActorTemplates();
        std::cout << std::to_string(available_actors.size()) << " actor templates are available" << std::endl;
        std::optional<std::string> van_uri;

        for (const auto& [uri, actor] : available_actors)
        {
            if (uri.find("Van") != std::string::npos)
            {
                van_uri = uri;
            }
        }

        auto van_actor_handle = external_scenario_proxy.PrepareActor(*van_uri);
        std::cout << *van_uri << " actor template prepared." << std::endl;

        //Add actors through the API while giving the Actor the necessary parameters such as position, rotation, etc
        scenarios::external::interface::ActorState actor_state1{};
        actor_state1.m_location = { 25, -2.0, 0.3f };
        actor_state1.m_rotation = { 180, 0, 0 };
        external_scenario_proxy.AddActor("Van_0", van_actor_handle, actor_state1, true);

        actor_state1.m_location = { -15, 10, 0 };
        actor_state1.m_rotation = { -90, 0, 0 };
        external_scenario_proxy.AddActor("Van_1", van_actor_handle, actor_state1);

        // Multiple actors (of the same type) along a polyline with a desired density
        std::vector<aim::sim::api::float3> polyline;
        polyline.push_back({ -20.f, -25.f, 0.f });
        polyline.push_back({ -10.f, -25.f, 0.f });
        polyline.push_back({ 0.f, -15.f, 0.f });

        external_scenario_proxy.PlaceActors(van_actor_handle, polyline, aim::sim::scenarios::external::interface::ActorPlacementType::Polyline, 0.8f);

        // Fill the polygon with multiple actors (of the same type) and with a desired density
        std::vector<aim::sim::api::float3> polygon;
        polygon.push_back({ -10.f, 5.f, 0.f });
        polygon.push_back({ 0.f, 5.f, 0.f });
        polygon.push_back({ 10.f, 25.f, 0.f });
        polygon.push_back({ -10.f, 25.f, 0.f });

        external_scenario.GetExternalScenario().PlaceActors(
            van_actor_handle, polygon, aim::sim::scenarios::external::interface::ActorPlacementType::Fill, 0.65f);
    }

    /// @brief The Start callback is triggered when the Start function is called on a simulation object
    /// @param creation_interface An interface object for actor creation (exo-vehicles, pedestrians, and obstacles)
    /// @param start_event The data structure contains the states (location, rotation, and the IsActive flag) of the actors
    /// @return The return value of the Start callback is a map struct with the new state of the ego-vehicle
    scenarios::external::interface::StartEvent Start(
        scenarios::external::interface::ExternalScenarioProxy::CreationInterface&,
        scenarios::external::interface::StartEvent event)
    {
        std::cout << "Simulation started" << std::endl;

        //Find ego among vehicles
        const auto& vehicle_info = m_scenario_info.vehicle_info;
        for (const auto& vehicle : vehicle_info)
        {
            if (vehicle.is_ego)
            {
                m_ego_id = vehicle.vehicle_id;
            }
        }

        //Get Initial location/rotation for it
        api::float3 location;
        api::rotation_ypr rotation;
        const auto& first_step = m_scenario_info.steps[0];
        for (const auto& vehicle : first_step.vehicles)
        {
            if (vehicle.id == m_ego_id)
            {
                location = { vehicle.position_x, vehicle.position_y, vehicle.position_z };
                rotation = { api::degrees(vehicle.orientation_yaw), api::degrees(vehicle.orientation_pitch), api::degrees(vehicle.orientation_roll) };
            }
        }

        // here we can setup ego's position to start value. "ego" should be replaced with the desired ego name
        event.m_ego_states["ego"].m_location = location;
        event.m_ego_states["ego"].m_rotation = rotation;
        event.m_ego_states["ego"].m_linear_velocity = api::float3{ 1.f, 2.f, 3.f };          // Test velocity value
        event.m_ego_states["ego"].m_angular_velocity = api::float3{ 4.f, 5.f, 6.f };         // Test angular velocity value
        event.m_ego_states["ego"].m_linear_acceleration = api::float3{ 7.f, 8.f, 9.f };      // Test acceleration value
        event.m_ego_states["ego"].m_angular_acceleration = api::float3{ 10.f, 11.f, 12.f };  // Test angular acceleratio value

        return event;
    }

    /// @brief The Drive callback is called in each Step before the world update
    /// @param creation_interface An interface object for actor creation (exo-vehicles, pedestrians, and obstacles)
    /// @param event The data structure contains the states (location, rotation, and the IsActive flag) of the actors
    /// @return The return value of the Drive callback contains the new states of the already created objects
    scenarios::external::interface::DriveEvent Drive(
        scenarios::external::interface::ExternalScenarioProxy::CreationInterface&,
        scenarios::external::interface::DriveEvent event)
    {
        // Random values for test purposes
        api::float3 velocity{ static_cast<float>(m_step_counter), 0.f, 0.f };          // Test velocity value
        api::float3 angular_velocity{ 0.f, static_cast<float>(m_step_counter), 0.f };  // Test angular velocity value
        api::float3 acceleration{ 0.f, 0.f, static_cast<float>(m_step_counter) };      // Test acceleration value
        api::float3 angular_acceleration{ static_cast<float>(m_step_counter), static_cast<float>(m_step_counter),
                                          static_cast<float>(m_step_counter) };  // Test angular acceleration value

        // here you can decide to continue to run the simulation or not
        ++m_step_counter;
        // loop scenario
        m_step_counter = m_step_counter % (m_scenario_info.steps.size());

        auto prev_objects = m_objects;
        m_objects.clear();

        [[maybe_unused]] const auto& current_step = m_scenario_info.steps[m_step_counter];

        event.m_ego_states["ego"].m_location = api::float3{ -24, -5.25, 1 };  // Test ego location value
        event.m_ego_states["ego"].m_rotation = api::rotation_ypr{ 0, 0, 0 };

        //Moving a kinematic actor
        event.m_actor_states["Van_0"].m_location.x -= 0.1f;

        return event;
    }
};
}
