/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <external_scenario_application.h>

using namespace aim::sim::external_scenario_application;

/// @brief Callback container for the AddActor external scenario
class AddActorCallbackContainer : public CallbackContainerBase
{
public:
    /// @brief Returns the InitFunction of the callback container
    /// @return InitFunction which is called when the external scenario is initialized
    InitCallback GetInitCallback() override
    {
        return [&](ExternalScenarioApplication& external_scenario_app)
        {
            auto available_actors = external_scenario_app.GetSimulation().GetActorTemplates();
            std::optional<std::string> busstop_uri;
            for (const auto& [uri, actor] : available_actors)
            {
                if (uri.find("BusstopA") != std::string::npos)
                {
                    busstop_uri = uri;
                }
            }
            std::cout << "bus stop " << *busstop_uri << std::endl;
            m_busstop_actor_handle = external_scenario_app.GetExternalScenario().PrepareActor(*busstop_uri);
        };
    }

    /// @brief Returns the StartFunction of the callback container
    /// @return StartFunction which is called when the Start function is called on a simulation object
    StartCallback GetStartCallback() override
    {
        return [&](auto creation_interface, auto start_event)
        {
            aim::sim::scenarios::external::interface::ActorState actor_state1{};
            actor_state1.m_location = { -5.06539f, 1.64462f, -0.0734676f };
            actor_state1.m_rotation = { -90, 0, 0 };

            creation_interface.AddActor("busstop_1", *m_busstop_actor_handle, actor_state1, false);

            return start_event;
        };
    }

private:
    std::optional<aim::sim::scenarios::external::interface::ExternalScenarioProxy::ActorCreationHandle>
        m_busstop_actor_handle;  ///< Handle for the bus stop actor
};
