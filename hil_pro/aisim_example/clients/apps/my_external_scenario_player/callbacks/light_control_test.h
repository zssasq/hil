/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <external_scenario_application.h>

namespace aim::sim::external_scenario_application {

/// @brief Callback container for the LightControlTest external scenario
class LightControlTestCallbackContainer : public CallbackContainerBase
{
    /// @brief Returns the DriveFunction of the callback container
    /// @return DriveFunction which is called in each Step before the world update
    DriveCallback GetDriveCallback() override
    {
        return [](auto, auto event)
        {
            const auto seconds = event.m_simulation_time.count() * 1e-6;

            auto& ego_actor_state = event.m_ego_states.begin()->second;

            ego_actor_state.m_location = { 0, 0, 0 };

            if (seconds < 5)
            {
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "left_turn_indicator" }] = true;
            }
            else if (seconds < 10)
            {
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "right_turn_indicator" }] = true;
            }
            else if (seconds < 15)
            {
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "left_turn_indicator" }] = false;
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "right_turn_indicator" }] = false;
            }
            else if (seconds < 20)
            {
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "" }] = true;
            }
            else if (seconds < 25)
            {
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "high_beam_headlight" }] = true;
            }
            else if (seconds < 30)
            {
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "low_beam_headlight" }] = true;
            }
            else if (seconds < 35)
            {
                ego_actor_state.m_light_control_group_states[{ "Vehicle", "hazard_warning" }] = true;
            }

            return event;
        };
    }
};

}
