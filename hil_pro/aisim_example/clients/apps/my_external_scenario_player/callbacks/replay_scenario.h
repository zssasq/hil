/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <external_scenario_application.h>

#include <aimotive/simulator/utils/color/color.h>
#include <aimotive/simulator/utils/nlohmann_serializers/interface/nlohmann_serializer_helpers.h>

#include <nlohmann/json.hpp>


/// @brief Struct to store trailer angles
struct TrailerAngles
{
    float yaw;    ///< Yaw angle
    float pitch;  ///< Pitch angle
    float roll;   ///< Roll angle
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TrailerAngles, yaw, pitch, roll)

///@brief Struct to store step object parameters
struct StepObjectParams
{
    int id;                                       ///< Object id
    float position_x;                             ///< X position
    float position_y;                             ///< Y position
    float position_z;                             ///< Z position
    float orientation_yaw;                        ///< Yaw orientation
    float orientation_pitch;                      ///< Pitch orientation
    float orientation_roll;                       ///< Roll orientation
    std::optional<TrailerAngles> trailer_angles;  ///< Trailer angles
};

inline void to_json(nlohmann::json& nlohmann_json_j, const StepObjectParams& nlohmann_json_t)
{
    NLOHMANN_JSON_TO(id)
    NLOHMANN_JSON_TO(position_x)
    NLOHMANN_JSON_TO(position_y)
    NLOHMANN_JSON_TO(position_z)
    NLOHMANN_JSON_TO(orientation_yaw)
    NLOHMANN_JSON_TO(orientation_pitch)
    NLOHMANN_JSON_TO(orientation_roll)
    AIM_NLOHMANN_JSON_TO_OPTIONAL(trailer_angles)
}

inline void from_json(const nlohmann::json& nlohmann_json_j, StepObjectParams& nlohmann_json_t)
{
    NLOHMANN_JSON_FROM(id)
    NLOHMANN_JSON_FROM(position_x)
    NLOHMANN_JSON_FROM(position_y)
    NLOHMANN_JSON_FROM(position_z)
    NLOHMANN_JSON_FROM(orientation_yaw)
    NLOHMANN_JSON_FROM(orientation_pitch)
    NLOHMANN_JSON_FROM(orientation_roll)
    AIM_NLOHMANN_JSON_FROM_OPTIONAL(trailer_angles)
}

/// @brief Struct to store pedestrian parameters
struct StepObjectPedestrianParams
{
    int id;                        ///< Pedestrian id
    float position_x;              ///< X position
    float position_y;              ///< Y position
    float position_z;              ///< Z position
    float orientation_yaw;         ///< Yaw orientation
    float orientation_pitch;       ///< Pitch orientation
    float orientation_roll;        ///< Roll orientation
    std::string condition_string;  ///< Condition string
    float linear_speed;            ///< Linear speed
    float yaw_speed;               ///< Yaw speed
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    StepObjectPedestrianParams,
    id,
    position_x,
    position_y,
    position_z,
    orientation_yaw,
    orientation_pitch,
    orientation_roll,
    condition_string,
    linear_speed,
    yaw_speed)

/// @brief Struct to store vehicle parameters
struct VehicleInfo
{
    int vehicle_id;                   ///< Vehicle id
    std::string color;                ///< Vehicle color
    std::optional<std::string> type;  ///< Vehicle type
    std::string subset;               ///< Vehicle subset
    bool is_ego;                      ///< Is ego vehicle
    float width;                      ///< Vehicle width
    float length;                     ///< Vehicle length

    std::optional<std::string> tractor_type;    ///< Tractor type
    std::optional<std::string> tractor_subset;  ///< Tractor subset
    std::optional<std::string> trailer_type;    ///< Trailer type
    std::optional<std::string> trailer_subset;  ///< Trailer subset

    aim::sim::api::float4x4 tractor_origin{ 1.0f };  ///< Tractor origin
    aim::sim::api::float4x4 trailer_origin{ 1.0f };  ///< Trailer origin
};

inline void to_json(nlohmann::json& nlohmann_json_j, const VehicleInfo& nlohmann_json_t)
{
    NLOHMANN_JSON_TO(vehicle_id);
    NLOHMANN_JSON_TO(color);
    AIM_NLOHMANN_JSON_TO_OPTIONAL(type);
    NLOHMANN_JSON_TO(is_ego);
    NLOHMANN_JSON_TO(width);
    NLOHMANN_JSON_TO(length);

    if (nlohmann_json_t.subset == "null")
    {
        nlohmann_json_j["subset"] = nullptr;
    }
    else
    {
        nlohmann_json_j["subset"] = nlohmann_json_t.subset;
    }

    AIM_NLOHMANN_JSON_TO_OPTIONAL(tractor_type);
    AIM_NLOHMANN_JSON_TO_OPTIONAL(tractor_subset);
    AIM_NLOHMANN_JSON_TO_OPTIONAL(trailer_type);
    AIM_NLOHMANN_JSON_TO_OPTIONAL(trailer_subset);

    NLOHMANN_JSON_TO(tractor_origin);
    NLOHMANN_JSON_TO(trailer_origin);
}

inline void from_json(const nlohmann::json& nlohmann_json_j, VehicleInfo& nlohmann_json_t)
{
    NLOHMANN_JSON_FROM(vehicle_id);
    NLOHMANN_JSON_FROM(color);
    AIM_NLOHMANN_JSON_FROM_OPTIONAL(type);
    NLOHMANN_JSON_FROM(is_ego);
    NLOHMANN_JSON_FROM(width);
    NLOHMANN_JSON_FROM(length);

    if (nlohmann_json_j.at("subset") == nullptr)
    {
        nlohmann_json_t.subset = "null";
    }
    else
    {
        nlohmann_json_t.subset = nlohmann_json_j.at("subset");
    }

    AIM_NLOHMANN_JSON_FROM_OPTIONAL(tractor_type);
    AIM_NLOHMANN_JSON_FROM_OPTIONAL(tractor_subset);
    AIM_NLOHMANN_JSON_FROM_OPTIONAL(trailer_type);
    AIM_NLOHMANN_JSON_FROM_OPTIONAL(trailer_subset);

    AIM_NLOHMANN_JSON_FROM_DEFAULT_VALUE(tractor_origin);
    AIM_NLOHMANN_JSON_FROM_DEFAULT_VALUE(trailer_origin);
}

/// @brief Struct to store step info
struct StepInfo
{
    std::vector<StepObjectPedestrianParams> pedestrians;  ///< Pedestrian parameters
    std::vector<StepObjectParams> vehicles;               ///< Vehicle parameters
    double step_time;                                     ///< Step time
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StepInfo, pedestrians, vehicles, step_time)

/// @brief Struct to store obstacle parameters
struct Obstacle
{
    std::string name;         ///< Obstacle name
    float position_x;         ///< X position
    float position_y;         ///< Y position
    float position_z;         ///< Z position
    float orientation_roll;   ///< Roll orientation
    float orientation_pitch;  ///< Pitch orientation
    float orientation_yaw;    ///< Yaw orientation
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Obstacle, name, position_x, position_y, position_z, orientation_roll, orientation_pitch, orientation_yaw)

/// @brief Struct to store scenario info
struct ScenarioInfo
{
    std::string map;                        ///< Map name
    std::vector<StepInfo> steps;            ///< Step info
    std::vector<VehicleInfo> vehicle_info;  ///< Vehicle info
    std::vector<Obstacle> obstacles;        ///< Obstacle info
    //bool m_active = true;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ScenarioInfo, map, steps, vehicle_info, obstacles)

/// @brief Reconstructs the scenario from the scenario log
ScenarioInfo ReconstructScenario(std::string scenario_log_path)
{
    std::ifstream input(scenario_log_path);
    if (!input)
    {
        throw std::runtime_error("Failed to open scenario_log from path: \"" + scenario_log_path + "\"");
    }
    std::stringstream buff;
    buff << input.rdbuf();

    auto json = nlohmann::json::parse(buff.str());
    return json.get<ScenarioInfo>();
}

constexpr std::string_view s_scenario_log_path = "../data/scenarios/external_scenario_description.json";  ///< Path to the scenario log
constexpr std::string_view s_scenario_log_path_without_trailer =
    "../data/scenarios/external_scenario_description_without_trailer.json";  ///< Path to the scenario log without trailer

namespace aim::sim::external_scenario_application {

/// @brief Callback container for the example replay_scenario external scenario
class ReplayScenarioCallbackContainer : public CallbackContainerBase
{
public:
    /// @brief Constructor for the ReplayScenarioCallbackContainer
    ReplayScenarioCallbackContainer()
        : m_scenario_info(ReconstructScenario(std::string(s_scenario_log_path)))
    {
    }

    /// @brief Returns the InitFunction of the callback container
    /// @return InitFunction which is called when the external scenario is initialized
    InitCallback GetInitCallback() override final
    {
        return std::bind(&ReplayScenarioCallbackContainer::Init, this, std::placeholders::_1);
    }

    /// @brief Returns the StartFunction of the callback container
    /// @return StartFunction which is called when the Start function is called on a simulation object
    StartCallback GetStartCallback() override final
    {
        return std::bind(&ReplayScenarioCallbackContainer::Start, this, std::placeholders::_1, std::placeholders::_2);
    }

    /// @brief Returns the DriveFunction of the callback container
    /// @return DriveFunction which is called in each Step before the world update
    DriveCallback GetDriveCallback() override final
    {
        return std::bind(&ReplayScenarioCallbackContainer::Drive, this, std::placeholders::_1, std::placeholders::_2);
    }


private:
    ScenarioInfo m_scenario_info;        ///< Scenario info
    size_t m_step_counter = 0;           ///< Current step of the external scenario
    int m_ego_id = -1;                   ///< Ego vehicle id
    std::vector<std::string> m_objects;  ///< List of objects in the scenario

    /// @brief Initializes the external scenario
    /// @param external_scenario_app The external scenario object
    void Init(ExternalScenarioApplication& external_scenario_app)
    {
        std::map<std::string, utils::traffic_databases::interface::NamedColor> named_colors = external_scenario_app.GetSimulator().GetNamedVehicleColors();
        auto ResolveColor = [&named_colors](const std::string& color_name) -> std::optional<color::SRgbaU8>
        {
            if (auto named_color_it = named_colors.find(color_name); named_color_it != std::end(named_colors))
            {
                return named_color_it->second.m_color;
            }
            return color::SRgbaU8::FromHexString(color_name);
        };

        auto& external_scenario_proxy = external_scenario_app.GetExternalScenario();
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
                bool has_tractor_trailer = false;

                scenarios::external::interface::ExternalScenarioProxy::VehicleTemplate tractor_template;
                scenarios::external::interface::ExternalScenarioProxy::VehicleTemplate trailer_template;
                scenarios::external::interface::ExternalScenarioProxy::VehicleTemplate vehicle_template;

                if (vehicle_info.tractor_subset.has_value() && vehicle_info.tractor_type.has_value() && vehicle_info.trailer_subset.has_value()
                    && vehicle_info.trailer_type.has_value())
                {
                    tractor_template = external_scenario_proxy.PrepareVehicle(*vehicle_info.tractor_type, *vehicle_info.tractor_subset);
                    trailer_template = external_scenario_proxy.PrepareVehicle(*vehicle_info.trailer_type, *vehicle_info.trailer_subset);
                    has_tractor_trailer = true;
                }
                else
                {
                    vehicle_template = external_scenario_proxy.PrepareVehicle(*vehicle_info.type, vehicle_info.subset);
                }
                // Set start location & rotation
                auto it = std::find_if(
                    start_step.vehicles.begin(), start_step.vehicles.end(),
                    [&vehicle_info](StepObjectParams& vehicle_in_step) { return vehicle_in_step.id == vehicle_info.vehicle_id; });
                api::float3 start_location = { it->position_x, it->position_y, it->position_z };
                api::rotation_ypr start_rotation = { api::degrees(it->orientation_yaw), api::degrees(it->orientation_pitch),
                                                     api::degrees(it->orientation_roll) };

                // And add it through the scenario API
                scenarios::external::interface::ActorState actor_state{ start_location, start_rotation,       velocity, angular_velocity,
                                                                        acceleration,   angular_acceleration, {},       ResolveColor(vehicle_info.color) };
                if (has_tractor_trailer)
                {
                    auto tractor_name = "exo_tractor_" + std::to_string(vehicle_info.vehicle_id);
                    auto trailer_name = "exo_trailer_" + std::to_string(vehicle_info.vehicle_id);
                    auto tractor_trailer_name = "exo_tractor_trailer_" + std::to_string(vehicle_info.vehicle_id);
                    external_scenario_proxy.AddExoVehicle(tractor_name, tractor_template, actor_state);
                    external_scenario_proxy.AddExoVehicle(trailer_name, trailer_template, actor_state);

                    scenarios::external::interface::TractorTrailer tractor_trailer;

                    tractor_trailer.m_tractor_name = tractor_name;

                    auto& trailer = tractor_trailer.m_trailers.emplace_back();

                    trailer.m_trailer_name = trailer_name;
                    trailer.m_default_connection_geometry.m_tractor_origin = vehicle_info.tractor_origin;
                    trailer.m_default_connection_geometry.m_trailer_origin = vehicle_info.trailer_origin;

                    external_scenario_proxy.AddTractorTrailer(tractor_trailer_name, std::move(tractor_trailer));
                }
                else
                {
                    external_scenario_proxy.AddExoVehicle("exo_" + std::to_string(vehicle_info.vehicle_id), vehicle_template, std::move(actor_state));
                }
            }
        }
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
        for (auto& [name, state] : event.m_actor_states)
        {
            if (name.find("busstop") != std::string::npos)
            {
                std::cout << "Something wrong! Static actor's state shouldn't be here!" << std::endl;
            }
            if (name.find("barrel_") != std::string::npos)
            {
                // if (g_log_trace)
                // {
                //     std::cout << "Moving the barrel:" << name << std::endl;
                // }
                if (m_scenario_info.steps.size() - 1 == m_step_counter)
                {
                    state.m_location.x -= (m_step_counter - 1) * 0.1f;
                }
                state.m_location.x += 0.1f;
            }
        }

        // here you can decide to continue to run the simulation or not
        ++m_step_counter;

        // Random values for test purposes
        api::float3 velocity{ static_cast<float>(m_step_counter), 0.f, 0.f };          // Test velocity value
        api::float3 angular_velocity{ 0.f, static_cast<float>(m_step_counter), 0.f };  // Test angular velocity value
        api::float3 acceleration{ 0.f, 0.f, static_cast<float>(m_step_counter) };      // Test acceleration value
        api::float3 angular_acceleration{ static_cast<float>(m_step_counter), static_cast<float>(m_step_counter),
                                          static_cast<float>(m_step_counter) };  // Test angular acceleration value

        // loop scenario
        m_step_counter = m_step_counter % (m_scenario_info.steps.size());

        auto prev_objects = m_objects;
        m_objects.clear();

        const auto& current_step = m_scenario_info.steps[m_step_counter];

        // Move our objects according to current_step info
        for (auto& vehicle : current_step.vehicles)
        {
            api::float3 location = { vehicle.position_x, vehicle.position_y, vehicle.position_z };
            api::rotation_ypr rotation = { api::degrees(vehicle.orientation_yaw), api::degrees(vehicle.orientation_pitch),
                                           api::degrees(vehicle.orientation_roll) };

            std::optional<api::rotation_ypr> trailer_angles;
            if (vehicle.trailer_angles.has_value())
            {
                auto& angles = vehicle.trailer_angles.value();
                trailer_angles = { angles.yaw, angles.pitch, angles.roll };
            }

            // Set the new ego/exo values depending on which one we are processing
            if (vehicle.id == m_ego_id)
            {
                event.m_ego_states["ego"].m_location = location;
                event.m_ego_states["ego"].m_rotation = rotation;
                event.m_ego_states["ego"].m_linear_velocity = velocity;
                event.m_ego_states["ego"].m_angular_velocity = angular_velocity;
                event.m_ego_states["ego"].m_linear_acceleration = acceleration;
                event.m_ego_states["ego"].m_angular_acceleration = angular_acceleration;
                event.m_ego_states["ego"].m_active = true;
                event.m_ego_states["ego"].m_snap_wheels = true;
                event.m_ego_states["ego"].m_snap_chassis = true;
                event.m_ego_states["ego"].m_trailers_angles.clear();
                if (trailer_angles.has_value())
                {
                    event.m_ego_states["ego"].m_trailers_angles.push_back(trailer_angles.value());
                    event.m_ego_states["ego"].m_relative_trailers_angles = true;
                }
            }
            else
            {
                std::string vehicle_id = "exo_" + std::to_string(vehicle.id);
                std::string tractor_id = "exo_tractor_" + std::to_string(vehicle.id);
                auto vehicle_it = event.m_exo_states.find(vehicle_id);
                auto tractor_it = event.m_exo_states.find(tractor_id);

                std::optional<std::string> found_id;

                if (vehicle_it != event.m_exo_states.end())
                {
                    found_id = vehicle_id;
                }
                else if (tractor_it != event.m_exo_states.end())
                {
                    found_id = tractor_id;
                    event.m_exo_states["exo_trailer_" + std::to_string(vehicle.id)].m_active = true;
                    event.m_exo_states["exo_trailer_" + std::to_string(vehicle.id)].m_snap_wheels = false;
                }
                if (found_id)
                {
                    // here you can move the already created objects
                    event.m_exo_states[*found_id].m_location = location;
                    event.m_exo_states[*found_id].m_rotation = rotation;
                    event.m_exo_states[*found_id].m_linear_velocity = velocity;
                    event.m_exo_states[*found_id].m_angular_velocity = angular_velocity;
                    event.m_exo_states[*found_id].m_linear_acceleration = acceleration;
                    event.m_exo_states[*found_id].m_angular_acceleration = angular_acceleration;
                    event.m_exo_states[*found_id].m_active = true;
                    event.m_exo_states[*found_id].m_trailers_angles.clear();
                    event.m_exo_states[*found_id].m_snap_wheels = true;
                    if (trailer_angles.has_value())
                    {
                        event.m_exo_states[*found_id].m_trailers_angles.push_back(trailer_angles.value());
                        event.m_exo_states[*found_id].m_relative_trailers_angles = true;
                    }
                }

                m_objects.push_back(found_id.has_value() ? *found_id : vehicle_id);
                if (found_id.has_value() && *found_id == "exo_tractor_" + std::to_string(vehicle.id))
                {
                    m_objects.push_back("exo_trailer_" + std::to_string(vehicle.id));
                }
            }
        }

        // Deactivate exos which have despawned according to scenario step
        for (auto& obj : prev_objects)
        {
            if (std::find(m_objects.begin(), m_objects.end(), obj) == m_objects.end())
            {
                event.m_exo_states[obj].m_active = false;
            }
        }

        // Move pedestrians
        for (const auto& pedestrian : current_step.pedestrians)
        {
            std::string id = "ped_" + std::to_string(pedestrian.id);

            api::float3 location = { pedestrian.position_x, pedestrian.position_y, pedestrian.position_z };
            api::rotation_ypr rotation = { api::degrees(pedestrian.orientation_yaw), api::degrees(pedestrian.orientation_pitch),
                                           api::degrees(pedestrian.orientation_roll) };

            if (auto it = event.m_pedestrian_states.find(id); it != event.m_pedestrian_states.end())
            {
                // here you can move the already created objects
                event.m_pedestrian_states[id].m_location = location;
                event.m_pedestrian_states[id].m_rotation = rotation;
                event.m_pedestrian_states[id].m_linear_velocity = velocity;
                event.m_pedestrian_states[id].m_angular_velocity = angular_velocity;
                event.m_pedestrian_states[id].m_linear_acceleration = acceleration;
                event.m_pedestrian_states[id].m_angular_acceleration = angular_acceleration;
                event.m_pedestrian_states[id].m_active = true;
                event.m_pedestrian_states[id].m_condition_string = pedestrian.condition_string;
                event.m_pedestrian_states[id].m_linear_speed = pedestrian.linear_speed;
                event.m_pedestrian_states[id].m_yaw_speed = pedestrian.yaw_speed;
                event.m_pedestrian_states[id].m_snap_to_ground = true;
            }
        }

        return event;
    }
};

}
