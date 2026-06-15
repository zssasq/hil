/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include "driving_algorithm.h"
#include <aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h>

#include <SDL.h>

#include <glm/glm.hpp>

#include <optional>

/// @brief Example Adaptive Cruise Control algorithm where the ego vehicle maintains a safe distance from the lead car
class MyACCAlgorithm : public DrivingAlgorithm
{
public:
    using DrivingAlgorithm::DrivingAlgorithm;

    /// @brief Constructor
    /// @param[in] step_time The time step of the simulation
    /// @param[in] safety_distance_seconds The target time gap between the ego and lead car [s]
    /// @param[in] default_spacing The standstill default spacing [m]
    /// @param[in] speed_limit The speed limit of the ego vehicle [m/s]
    /// @param[in] lane_monitor The lane monitor for tracking the current lane index
    MyACCAlgorithm(aim::sim::time::Duration step_time, float safety_distance_seconds, float default_spacing, float speed_limit, LaneMonitor* lane_monitor)
        : m_default_spacing(default_spacing)
        , m_safety_distance_seconds(safety_distance_seconds)
        , m_speed_limit(speed_limit)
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
                            m_vehicle_speed = CalculateEgoSpeed(msg, m_delta_time);
                            CalculateDistanceFromLeadCar(msg);

                            osi_ground_truth_message = std::make_shared<decltype(msg)>(std::move(msg));
                        });
                    m_sensors[sensor.m_name] = std::move(osi_ground_truth_sensor);
                }
            }

            m_keyboard_state = SDL_GetKeyboardState(NULL);
        };
    }

    /// @brief Returns the DriveFunction to be executed in the DriverApplication's PreStep stage
    /// @return The DriveFunction which returns the calculated throttle value
    /// @details The function calculates the PID output based on the speed error and the distance error
    DriveFunction GetDriveFunction() override
    {
        return [&]()
        {
            CheckKeyboardState();

            if (m_safe_distance > 0 && m_distance_from_lead_car.has_value())
            {
                // If the relative distance is larger than the safe distance then the speed control will be enabled otherwise the distance control will be used
                // PID usually overshoots the target value, so we add 5 meters to the safe distance to avoid switching to speed control
                m_distance_from_lead_car > m_safe_distance + 5 ? m_error = m_speed_limit - m_vehicle_speed
                                                               : m_error = m_distance_from_lead_car.value() - m_safe_distance;
            }
            else
            {
                // If there is no lead car then the speed control will be enabled
                m_error = m_speed_limit - m_vehicle_speed;
            }

            m_proportional = m_proportional_gain * m_error;
            m_integral = m_integral + (m_error * m_integral_gain * m_delta_time);
            m_derivative = m_derivative_gain * (m_previous_error - m_error) / m_delta_time;

            m_output = m_proportional + m_integral + m_derivative;
            std::cout << "ACC PID output: " << m_output << std::endl;
            m_pedal_position = std::clamp(m_output, -1.0f, 1.0f);  // Limiting the output to [-1, 1]

            m_previous_error = m_error;
            return m_pedal_position;
        };
    }

    /// @brief Updates the pedal and speed values for visualization
    void UpdatePedalAndSpeedValues()
    {
        m_pedal_values[m_values_offset] = m_pedal_position;
        m_speed_values[m_values_offset] = m_vehicle_speed;
        m_values_offset = (m_values_offset + 1) % m_visualization_arr_size;
    }

    /// @brief Returns the current speed
    /// @return The current speed of the ego vehicle [m/s]
    float GetVehicleSpeed() const
    {
        return m_vehicle_speed;
    }

    /// @brief Returns the speed limit
    /// @return The speed limit of the ego vehicle [m/s]
    float GetSpeedLimit() const
    {
        return m_speed_limit;
    }

    /// @brief Returns the pedal position
    /// @return The pedal position of the ego vehicle [-1, 1]
    float GetPedalPosition() const
    {
        return m_pedal_position;
    }

    /// @brief Returns the distance from the lead car
    /// @return The distance from the lead car [m]
    std::optional<float> GetDistanceFromLeadCar() const
    {
        return m_distance_from_lead_car;
    }

    /// @brief Returns the current time gap between the ego and lead car
    /// @return The current time gap between the ego and lead car [s]
    std::optional<float> GetCurrentTimeGap() const
    {
        if (m_distance_from_lead_car.has_value())
        {
            return m_distance_from_lead_car.value() / m_vehicle_speed;
        }
        return std::nullopt;
    }

    /// @brief Returns the target time gap between the ego and lead car
    /// @return The target time gap between the ego and lead car [s]
    float GetTargetTimeGap() const
    {
        return m_safety_distance_seconds;
    }

    /// @brief Returns the PID output
    /// @return The PID output of the ACC algorithm
    float GetPIDOutput() const
    {
        return m_output;
    }

    /// @brief Returns the pedal values array for visualization
    /// @return The array of pedal values
    float* GetPedalValues()
    {
        return m_pedal_values;
    }

    /// @brief Returns the speed values array for visualization
    /// @return The array of speed values
    float* GetSpeedValues()
    {
        return m_speed_values;
    }

    /// @brief Returns the visualization array offset
    /// @return The offset of the visualization arrays
    int GetValuesOffset() const
    {
        return m_values_offset;
    }

    /// @brief Returns the ID of the lead car
    /// @return The ID of the lead car
    std::optional<uint64_t> GetLeadCarId() const
    {
        return m_lead_car_id;
    }

    // The variables below are modifiable from the DriverApplication GUI
    float m_default_spacing{ 0.0f };          ///< Standstill default spacing [m]
    float m_safety_distance_seconds{ 0.0f };  ///< Target time gap between the ego and lead car [s]
    float m_speed_limit{ 0.0f };              ///< Speed limit of ego vehicle [m/s]

    float m_proportional_gain{ 0.5f };  ///< Proportional Gain
    float m_integral_gain{ 0.05f };     ///< Integral gain
    float m_derivative_gain{ 0.01f };   ///< Derivative Gain

private:
    /// @brief Calculates the distance from the lead car which is the closest car to the ego in the same lane
    /// @param[in] msg The OSI Ground Truth sensor message
    void CalculateDistanceFromLeadCar(aim::sim::sensors::osi_ground_truth::interface::SensorCapture& msg)
    {
        m_safe_distance = 0;
        m_distance_from_lead_car = std::nullopt;
        m_lead_car_id.reset();
        aim::sim::api::float3 ego_position = { 0.0f, 0.0f, 0.0f };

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
            if (object.m_lane_id != static_cast<uint64_t>(m_lane_monitor->GetCurrentLaneIndex()) || object.m_id == msg.m_host_vehicle_id)
            {
                continue;
            }

            aim::sim::api::float3 relative_position = object.m_base.m_position - ego_position;

            // Calculate the angle between the ego and the exo vehicle
            float angle = static_cast<float>(atan2(relative_position.y, relative_position.x) * 180 / M_PI);

            // If the exo vehicle is behind the ego vehicle, skip it
            if (angle < 0)
            {
                continue;
            }

            float distance_from_current_car =
                sqrt(relative_position.x * relative_position.x + relative_position.y * relative_position.y + relative_position.z * relative_position.z);

            if (!m_distance_from_lead_car.has_value() || distance_from_current_car < m_distance_from_lead_car)
            {
                // Calculate safe distance and actual distance between the vehicles based on the absolute speed of the ego and the safety distance seconds
                m_distance_from_lead_car = distance_from_current_car;
                m_safe_distance = std::max(m_vehicle_speed * m_safety_distance_seconds, m_default_spacing);
                m_lead_car_id = object.m_id;
            }
        }
    }

    /// @brief Checks the state of the keyboard and adjusts the safety distance based on the input
    /// @details The safety distance can be adjusted by pressing the UP or DOWN arrow keys
    void CheckKeyboardState()
    {
        if (m_keyboard_state[SDL_SCANCODE_UP] && m_keyboard_state[SDL_SCANCODE_RCTRL])
        {
            m_safety_distance_seconds += 0.3f;
            m_integral = 0;
        }
        else if (m_keyboard_state[SDL_SCANCODE_DOWN] && m_keyboard_state[SDL_SCANCODE_RCTRL] && m_safety_distance_seconds > 0)
        {
            m_safety_distance_seconds -= 0.3f;
            m_integral = 0;
        }
        else if (m_keyboard_state[SDL_SCANCODE_UP])
        {
            m_safety_distance_seconds += 0.05f;
            m_integral = 0;
        }
        else if (m_keyboard_state[SDL_SCANCODE_DOWN] && m_safety_distance_seconds > 0)
        {
            m_safety_distance_seconds -= 0.05f;
            m_integral = 0;
        }
    }

    std::optional<float> m_distance_from_lead_car{ 0.0f };  ///< Actual distance between the ego and lead car [m]
    float m_safe_distance{ 0.0f };                          ///< Safe distance between the ego and lead car [m]
    float m_vehicle_speed{ 0.0f };                          ///< Actual speed of ego vehicle [m/s]

    float m_error{ 0.0f };           ///< Difference between setpoint and current output
    float m_previous_error{ 0.0f };  ///< Error in previous iteration

    float m_proportional{ 0.0f };  ///< The variance between the setpoint and the current process value
    float m_integral{ 0.0f };      ///< The previous variance from the setpoint
    float m_derivative{ 0.0f };    ///< The predicted future variance based on previous and current variance

    float m_delta_time{ 0.0f };  ///< The period of time over which the system measurements are sampled and adjusted
    float m_output{ 0.0f };      ///< Output calculated from Proportional term, Integral Term and Derivate Term

    float m_pedal_position{ 0.0f };  ///< Pedal position of the ego vehicle [-1, 1]

    const Uint8* m_keyboard_state;  ///< Current state of the keyboard

    LaneMonitor* m_lane_monitor = nullptr;  ///< Lane monitor for tracking the current lane index

    float m_pedal_values[m_visualization_arr_size];  ///< [GUI] Array to store pedal values for visualization
    float m_speed_values[m_visualization_arr_size];  ///< [GUI] Array to store speed values for visualization

    int m_values_offset = 0;  ///< [GUI] Pedal and speed values offset

    std::optional<uint64_t> m_lead_car_id;  ///< [GUI] ID of the lead car
};
