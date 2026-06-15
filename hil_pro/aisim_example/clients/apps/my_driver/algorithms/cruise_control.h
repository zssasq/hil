/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include "driving_algorithm.h"
#include "aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h"

#include <SDL.h>

/// @brief Example Cruise Control algorithm where the ego vehicle travels at a driver-set speed
class MyPIDCruiseControlAlgorithm : public DrivingAlgorithm
{
public:
    using DrivingAlgorithm::DrivingAlgorithm;

    /// @brief Constructor
    /// @param[in] step_time The time step of the simulation
    /// @param[in] target_speed The target speed of the ego vehicle [m/s]
    MyPIDCruiseControlAlgorithm(aim::sim::time::Duration step_time, float target_speed)
        : m_target_speed(target_speed)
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
    /// @details The PID controller calculates the throttle value based on the error between the target speed and the current speed
    DriveFunction GetDriveFunction() override
    {
        return [&]()
        {
            CheckKeyboardState();

            m_error = m_target_speed - m_vehicle_speed;
            m_proportional = m_proportional_gain * m_error;
            m_integral = m_integral + (m_error * m_integral_gain * m_delta_time);
            m_derivative = m_derivative_gain * (m_previous_error - m_error) / m_delta_time;

            m_output = m_proportional + m_integral + m_derivative;
            std::cout << "Cruise control PID output: " << m_output << std::endl;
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

    /// @brief Returns the current pedal position
    /// @return The current pedal position of the ego vehicle [-1, 1]
    float GetPedalPosition() const
    {
        return m_pedal_position;
    }

    /// @brief Returns the target speed
    /// @return The target speed of the ego vehicle [m/s]
    float GetTargetSpeed() const
    {
        return m_target_speed;
    }

    /// @brief Returns the PID output
    /// @return The PID output of the cruise control algorithm
    float GetPIDOutput() const
    {
        return m_output;
    }

    /// @brief Returns the pedal values for visualization
    /// @return The array of pedal values
    float* GetPedalValues()
    {
        return m_pedal_values;
    }

    /// @brief Returns the speed values for visualization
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

    /// @brief Resets the integral term of the PID controller
    void ResetIntegral()
    {
        m_integral = 0.f;
    }

    // The The variables below are modifiable from the DriverApplication GUI
    float m_target_speed{ 0.0f };  ///< Target speed of ego vehicle [m/s]

    float m_proportional_gain{ 3.0f };  ///< Proportional gain
    float m_integral_gain{ 0.005f };    ///< Integral gain
    float m_derivative_gain{ 0.001f };  ///< Derivative gain

private:
    /// @brief Checks the state of the keyboard and adjusts the target speed accordingly
    /// @details The target speed can be adjusted using the UP and DOWN arrow keys
    void CheckKeyboardState()
    {
        if (m_keyboard_state[SDL_SCANCODE_UP] && m_keyboard_state[SDL_SCANCODE_RCTRL])
        {
            m_target_speed += 1.f;
            m_integral = 0.f;
        }
        else if (m_keyboard_state[SDL_SCANCODE_DOWN] && m_keyboard_state[SDL_SCANCODE_RCTRL] && m_target_speed > 0)
        {
            m_target_speed -= 1.f;
            m_integral = 0.f;
        }
        else if (m_keyboard_state[SDL_SCANCODE_UP])
        {
            m_target_speed += 0.2f;
            m_integral = 0.f;
        }
        else if (m_keyboard_state[SDL_SCANCODE_DOWN] && m_target_speed > 0)
        {
            m_target_speed -= 0.2f;
            m_integral = 0.f;
        }
        else if (m_keyboard_state[SDL_SCANCODE_F1])
        {
            m_target_speed = 35.f;
            m_integral = 0.f;
        }
        else if (m_keyboard_state[SDL_SCANCODE_F2])
        {
            m_target_speed = 10.f;
            m_integral = 0.f;
        }
    }

    float m_vehicle_speed{ 0.0f };  ///< Actual speed of ego vehicle [m/s]

    float m_error{ 0.0f };           ///< Difference between setpoint and current output
    float m_previous_error{ 0.0f };  ///< Error in previous iteration

    float m_proportional{ 0.0f };  ///< The variance between the setpoint and the current process value
    float m_integral{ 0.0f };      ///< The previous variance from the setpoint
    float m_derivative{ 0.0f };    ///< The predicted future variance based on previous and current variance

    float m_delta_time{ 0.0f };  ///< The period of time over which the system measurements are sampled and adjusted
    float m_output{ 0.0f };      ///< Output calculated from Proportional Term, Integral Term and Derivate Term

    float m_pedal_position{ 0.0f };  ///< Pedal position of the ego vehicle [-1, 1]

    const Uint8* m_keyboard_state;  ///< Current state of the keyboard

    float m_pedal_values[m_visualization_arr_size];  ///< [GUI] Array to store pedal values for visualization
    float m_speed_values[m_visualization_arr_size];  ////< [GUI] Array to store speed values for visualization

    int m_values_offset = 0;  ///< [GUI] Pedal values offset
};
