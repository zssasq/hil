/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include "driving_algorithm.h"
#include "aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h"

#include <glm/glm.hpp>

#include <SDL.h>

/// @brief Example Lane Change algorithm where the ego vehicle changes lanes based on the distance from the lead and trailing cars
class MyLaneChangeAlgorithm : public DrivingAlgorithm
{
public:
    using DrivingAlgorithm::DrivingAlgorithm;

    /// @brief Constructor
    /// @param[in] step_time The time step of the simulation
    /// @param[in] safety_distance_seconds The target time egap between the ego and the lead/trailing car in the left/right lane [s]
    /// @param[in] lane_monitor The lane monitor for tracking the current lane index
    MyLaneChangeAlgorithm(aim::sim::time::Duration step_time, float safety_distance_seconds, LaneMonitor* lane_monitor)
        : m_safety_distance_seconds(safety_distance_seconds)
        , m_lane_monitor(lane_monitor)
    {
        m_delta_time = step_time.count() / 1000000.0f;
    }

    /// @brief Returns the InitFunction which initializes the OSI Ground Truth sensor
    /// @return The InitFunction to be executed in the DriverApplication's PreStart stage
    InitFunction GetInitFunction() override
    {
        return [&]()
        {
            auto sensor_descriptions = m_ego->GetSensorInfo();
            for (const auto& sensor : sensor_descriptions)
            {
                std::cout << sensor.m_name << " " << sensor.m_library_name << std::endl;

                if (sensor.m_library_name == "osi_ground_truth_sensor")
                {
                    auto osi_ground_truth_sensor = std::make_unique<aim::sim::sensors::osi_ground_truth::interface::OSIGroundTruthProxy>(
                        *m_ego, sensor.m_name,
                        [=](auto msg)
                        {
                            auto lanemark_distances = CalculateLaneMarkDistances(msg);
                            m_left_distance = lanemark_distances.first;
                            m_right_distance = lanemark_distances.second;

                            m_vehicle_speed = CalculateEgoSpeed(msg, m_delta_time);

                            CalculateDistanceFromCarLeftLaneOsi(msg, true);
                            CalculateDistanceFromCarLeftLaneOsi(msg, false);
                            CalculateDistanceFromCarRightLaneOsi(msg, true);
                            CalculateDistanceFromCarRightLaneOsi(msg, false);

                            m_distance_from_lead_car_left.has_value()&& m_vehicle_speed > 0.0f
                                ? m_time_gap_from_lead_car_left = m_distance_from_lead_car_left.value() / m_vehicle_speed
                                : m_time_gap_from_lead_car_left = std::nullopt;
                            m_distance_from_trailing_car_left.has_value()&& m_vehicle_speed > 0.0f
                                ? m_time_gap_from_trailing_car_left = m_distance_from_trailing_car_left.value() / m_vehicle_speed
                                : m_time_gap_from_trailing_car_left = std::nullopt;
                            m_distance_from_lead_car_right.has_value()&& m_vehicle_speed > 0.0f
                                ? m_time_gap_from_lead_car_right = m_distance_from_lead_car_right.value() / m_vehicle_speed
                                : m_time_gap_from_lead_car_right = std::nullopt;
                            m_distance_from_trailing_car_right.has_value()&& m_vehicle_speed > 0.0f
                                ? m_time_gap_from_trailing_car_right = m_distance_from_trailing_car_right.value() / m_vehicle_speed
                                : m_time_gap_from_trailing_car_right = std::nullopt;

                            osi_ground_truth_message = std::make_shared<decltype(msg)>(std::move(msg));
                        });
                    m_sensors[sensor.m_name] = std::move(osi_ground_truth_sensor);
                }
            }

            m_keyboard_state = SDL_GetKeyboardState(NULL);
        };
    }

    /// @brief Returns the DriveFunction to be executed in the DriverApplication's PreStep stage
    /// @return The DriveFunction which returns the calculated steering angle value
    /// @details The PID controller calculates the steering angle based on the error between the distance from the left and right lane marks
    DriveFunction GetDriveFunction() override
    {
        return [&]()
        {
            CheckKeyboardState();

            // If the lane change is initiated and the time gap from the lead and trailing cars is larger than the safety distance seconds then start lane changing
            if (m_left_change_initiated && (m_time_gap_from_lead_car_left > m_safety_distance_seconds || !m_distance_from_lead_car_left.has_value())
                && (m_time_gap_from_trailing_car_left > m_safety_distance_seconds || !m_distance_from_trailing_car_left.has_value()))
            {
                m_steering_angle += 1.0f;

                // If the vehicle crossed the target lane then stop steering to avoid oversteering
                if (m_left_distance < 0 || m_halfway_reached)
                {
                    m_steering_angle = 0.0f;
                    m_halfway_reached = true;
                }

                // If the vehicle is in the middle of the target lane then end lane change and enable lane keeping
                if (m_left_distance > 0 && m_right_distance > m_left_distance && m_halfway_reached)
                {
                    std::cout << "Lane change to the left finished successfully!" << std::endl;

                    m_halfway_reached = false;
                    m_left_change_initiated = false;
                    m_lane_monitor->IncreaseLaneIndex();
                }

                return m_steering_angle;
            }
            else if (
                m_right_change_initiated && (m_time_gap_from_lead_car_right > m_safety_distance_seconds || !m_distance_from_lead_car_right.has_value())
                && (m_time_gap_from_trailing_car_right > m_safety_distance_seconds || !m_distance_from_trailing_car_right.has_value()))
            {
                m_steering_angle -= 1.0f;

                // If the vehicle crossed the target lane then stop steering to avoid oversteering
                if (m_right_distance < 0 || m_halfway_reached)
                {
                    m_steering_angle = 0.0f;
                    m_halfway_reached = true;
                }

                // If the vehicle is in the middle of the target lane then end lane change and enable lane keeping
                if (m_right_distance > 0 && m_left_distance > m_right_distance && m_halfway_reached)
                {
                    std::cout << "Lane change to the right finished successfully!" << std::endl;

                    m_right_change_initiated = false;
                    m_halfway_reached = false;
                    m_lane_monitor->DecreaseLaneIndex();
                }

                return m_steering_angle;
            }
            else
            {
                m_error = m_left_distance - m_right_distance;

                m_proportional = m_proportional_gain * m_error;
                m_integral = m_integral + (m_error * m_integral_gain * m_delta_time);
                m_derivative = m_derivative_gain * (m_previous_error - m_error) / m_delta_time;
                m_output = m_proportional + m_integral + m_derivative;
                std::cout << "Lane Keeping PID output: " << m_output << std::endl;


                m_previous_error = m_error;
                m_steering_angle = std::clamp(m_output, -45.f, +45.f);
                return m_steering_angle;
            }
        };
    }

    /// @brief Initiate the left lane change
    void InitiateLeftChange()
    {
        m_left_change_initiated = true;
        m_integral = 0;
        m_steering_angle = 0.0f;
        m_right_change_initiated = false;
    }

    /// @brief Initiate the right lane change
    void InitiateRightChange()
    {
        m_right_change_initiated = true;
        m_integral = 0;
        m_steering_angle = 0.0f;
        m_left_change_initiated = false;
    }

    /// @brief Update the steering angle values for visualization
    void UpdateSteeringAngleValues()
    {
        m_steering_angle_values[m_values_offset] = m_steering_angle;
        m_values_offset = (m_values_offset + 1) % m_visualization_arr_size;
    }

    /// @brief Returns the current steering angle
    /// @return The current steering angle of the ego vehicle [deg]
    float GetSteeringAngle() const
    {
        return m_steering_angle;
    }

    /// @brief Returns the current distance from the lead car on the left lane
    /// @return The current distance from the lead car on the left lane [m]
    std::optional<float> GetTimeGapFromLeadCarLeft() const
    {
        return m_time_gap_from_lead_car_left;
    }

    /// @brief Returns the current distance from the lead car on the right lane
    /// @return The current distance from the lead car on the right lane [m]
    std::optional<float> GetTimeGapFromLeadCarRight() const
    {
        return m_time_gap_from_lead_car_right;
    }

    /// @brief Returns the current distance from the trailing car on the left lane
    /// @return The current distance from the trailing car on the left lane [m]
    std::optional<float> GetTimeGapFromTrailingCarLeft() const
    {
        return m_time_gap_from_trailing_car_left;
    }

    /// @brief Returns the current distance from the trailing car on the right lane
    /// @return The current distance from the trailing car on the right lane [m]
    std::optional<float> GetTimeGapFromTrailingCarRight() const
    {
        return m_time_gap_from_trailing_car_right;
    }

    /// @brief Returns the current distance from the lane mark on the left lane
    /// @return The current distance from the lane mark on the left lane [m]
    float GetDistanceFromLeftLaneMark() const
    {
        return m_left_distance;
    }

    /// @brief Returns the current distance from the lane mark on the right lane
    /// @return The current distance from the lane mark on the right lane [m]
    float GetDistanceFromRightLaneMark() const
    {
        return m_right_distance;
    }

    /// @brief Returns the PID output
    /// @return The PID output of the lane change algorithm
    float GetPIDOutput() const
    {
        return m_output;
    }

    /// @brief Returns the steering angle values for visualization
    /// @return The array of steering angle values
    float* GetSteeringAngleValues()
    {
        return m_steering_angle_values;
    }

    /// @brief Returns the visualization array offset
    /// @return The offset of the visualization arrays
    int GetValuesOffset() const
    {
        return m_values_offset;
    }

    // The variables below are modifiable from the DriverApplication GUI
    float m_proportional_gain{ 100.0f };  ///< Proportional gain
    float m_integral_gain{ 0.05f };       ///< Integral gain
    float m_derivative_gain{ 0.0001f };   ///< Derivative gain

    float m_safety_distance_seconds{ 0.0f };  ///< Safety time gap between the ego and the lead/trailing car in the left/right lane [s]
private:
    /// @brief Calculates the distance between the ego and the lead/trailing car on the left lane
    /// @param[in] msg The OSI Ground Truth sensor message
    /// @param[in] lead_car Flag to indicate if we are calculating the distance from the lead car or the trailing car
    void CalculateDistanceFromCarLeftLaneOsi(aim::sim::sensors::osi_ground_truth::interface::SensorCapture& msg, bool lead_car)
    {
        std::optional<float>& distance_from_car_left = lead_car ? m_distance_from_lead_car_left : m_distance_from_trailing_car_left;
        distance_from_car_left = std::nullopt;

        aim::sim::api::float3 ego_position{ 0.0f };

        for (const auto& object : msg.m_moving_objects)
        {
            if (object.m_id == msg.m_host_vehicle_id)
            {
                ego_position = object.m_base.m_position;
                break;
            }
        }

        for (const auto& object : msg.m_moving_objects)
        {
            if (object.m_lane_id != static_cast<uint64_t>(m_lane_monitor->GetCurrentLaneIndex()) + 1 || object.m_id == msg.m_host_vehicle_id)
            {
                continue;
            }

            aim::sim::api::float3 relative_position = object.m_base.m_position - ego_position;

            // Calculate the angle between the ego and the exo vehicle
            float angle = static_cast<float>(atan2(relative_position.y, relative_position.x) * 180 / M_PI);

            if (lead_car)
            {
                if (angle < 0)
                {
                    continue;
                }
            }
            else if (angle > 0)
            {
                continue;
            }

            float distance_from_current_car =
                sqrt(relative_position.x * relative_position.x + relative_position.y * relative_position.y + relative_position.z * relative_position.z);

            if (!distance_from_car_left.has_value() || distance_from_current_car < distance_from_car_left.value())
            {
                distance_from_car_left = distance_from_current_car;
            }
        }
    }

    /// @brief Calculates the distance between the ego and the lead/trailing car on the right lane
    /// @param[in] msg The OSI Ground Truth sensor message
    /// @param[in] lead_car Flag to indicate if we are calculating the distance from the lead car or the trailing car
    void CalculateDistanceFromCarRightLaneOsi(aim::sim::sensors::osi_ground_truth::interface::SensorCapture& msg, bool lead_car)
    {
        std::optional<float>& distance_from_car_right = lead_car ? m_distance_from_lead_car_right : m_distance_from_trailing_car_right;
        distance_from_car_right = std::nullopt;

        aim::sim::api::float3 ego_position{ 0.0f };

        for (const auto& object : msg.m_moving_objects)
        {
            if (object.m_id == msg.m_host_vehicle_id)
            {
                ego_position = object.m_base.m_position;
                break;
            }
        }

        for (const auto& object : msg.m_moving_objects)
        {
            if (object.m_lane_id != static_cast<uint64_t>(m_lane_monitor->GetCurrentLaneIndex()) - 1 || object.m_id == msg.m_host_vehicle_id)
            {
                continue;
            }

            aim::sim::api::float3 relative_position = object.m_base.m_position - ego_position;

            // Calculate the angle between the ego and the exo vehicle
            float angle = static_cast<float>(atan2(relative_position.y, relative_position.x) * 180 / M_PI);

            if (lead_car)
            {
                if (angle < 0)
                {
                    continue;
                }
            }
            else if (angle > 0)
            {
                continue;
            }

            float distance_from_current_car =
                sqrt(relative_position.x * relative_position.x + relative_position.y * relative_position.y + relative_position.z * relative_position.z);

            if (!distance_from_car_right.has_value() || distance_from_current_car < distance_from_car_right.value())
            {
                distance_from_car_right = distance_from_current_car;
            }
        }
    }

    /// @brief Checks the state of the keyboard and initiates the lane change based on the pressed keys
    /// @details The lane change is initiated if the left or right arrow key is pressed
    void CheckKeyboardState()
    {
        if (m_keyboard_state[SDL_SCANCODE_LEFT])
        {
            std::cout << "Lane change to the left initiated!" << std::endl;
            m_left_change_initiated = true;
            m_integral = 0;
            m_steering_angle = 0.0f;
        }
        else if (m_keyboard_state[SDL_SCANCODE_RIGHT])
        {
            std::cout << "Lane change to the right initiated!" << std::endl;
            m_right_change_initiated = true;
            m_integral = 0;
            m_steering_angle = 0.0f;
        }
    }

    float m_steering_angle{ 0.0f };  ///< Steering angle of the ego vehicle

    float m_left_distance{ 0.0f };   ///< Distance between front left rim and left lane mark [m]
    float m_right_distance{ 0.0f };  ///< Distance between front right rim and right lane mark [m]

    bool m_left_change_initiated = false;   ///< Flag to indicate if the left lane change is initiated
    bool m_right_change_initiated = false;  ///< Flag to indicate if the right lane change is initiated

    bool m_halfway_reached = false;  ///< Flag to indicate if the vehicle is halfway through the lane change

    std::optional<float> m_distance_from_lead_car_left;      ///< Actual distance between the ego and lead car on the left lane [m]
    std::optional<float> m_distance_from_trailing_car_left;  ///< Actual distance between the ego and trailing car on the left lane [m]
    std::optional<float> m_time_gap_from_lead_car_left;      ///< Time gap between the ego and lead car on the left lane [s]
    std::optional<float> m_time_gap_from_trailing_car_left;  ///< Time gap between the ego and trailing car on the left lane [s]

    std::optional<float> m_distance_from_lead_car_right;      ///< Actual distance between the ego and lead car on the right lane [m]
    std::optional<float> m_distance_from_trailing_car_right;  ///< Actual distance between the ego and trailing car on the right lane [m]
    std::optional<float> m_time_gap_from_lead_car_right;      ///< Time gap between the ego and lead car on the right lane [s]
    std::optional<float> m_time_gap_from_trailing_car_right;  ///< Time gap between the ego and trailing car on the right lane [s]

    float m_error{ 0.0f };           ///< Difference between setpoint and current output
    float m_previous_error{ 0.0f };  ///< Error in previous iteration

    float m_proportional{ 0.0f };  ///< The variance between the setpoint and the current process value
    float m_integral{ 0.0f };      ///< The previous variance from the setpoint
    float m_derivative{ 0.0f };    ///< The predicted future variance based on previous and current variance

    float m_delta_time{ 0.0f };  ///< The period of time over which the system measurements are sampled and adjusted
    float m_output{ 0.0f };      ///< Output calculated from Proportional Term, Integral Term and Derivate Term

    float m_vehicle_speed{ 0.0f };  ///< Ego vehicle speed calculated from the distance travelled in the last frame

    const Uint8* m_keyboard_state;  ///< Current state of the keyboard

    LaneMonitor* m_lane_monitor;  ///< Lane monitor for tracking the current lane index

    float m_steering_angle_values[m_visualization_arr_size];  ///< [GUI] Array to store the steering angle values for visualization
    int m_values_offset = 0;                                  ///< [GUI] Steering angle values offset
};
