/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include "driving_algorithm.h"
#include "aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_proxy.h"
#include <optional>
#include <iostream>
#include <algorithm>

/// @brief Example Lane Keeping algorithm where the ego vehicle adjusts the steering to travel within a marked lane
class MyLaneKeepingAlgorithm : public DrivingAlgorithm
{
public:
    using DrivingAlgorithm::DrivingAlgorithm;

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

                            if (m_right_distance != 0)
                            {
                                m_ratio = m_left_distance / m_right_distance;
                            }
                            else
                            {
                                m_ratio.reset();
                            }

                            osi_ground_truth_message = std::make_shared<decltype(msg)>(std::move(msg));
                        });
                    m_sensors[sensor.m_name] = std::move(osi_ground_truth_sensor);
                }
            }
        };
    }

    /// @brief Returns the DriveFunction to be executed in the DriverApplication's PreStep stage
    /// @return The DriveFunction which returns the calculated steering angle
    /// @details The steering angle is calculated based on the ratio of the left and right lane mark distances
    DriveFunction GetDriveFunction() override
    {
        return [&]()
        {
            if (m_ratio.has_value())
            {
                m_output = CalculateSteeringAngle(m_ratio.value());
                m_steering_angle = std::clamp(m_output, -45.0f, 45.0f);
            }
            else
            {
                m_steering_angle = 0.0f;
            }

            std::cout << "Steering wheel rotation: " << m_steering_angle << std::endl;
            return m_steering_angle;
        };
    }

    /// @brief Returns the steering angle value
    /// @return The steering angle value [deg]
    float GetSteeringAngle() const
    {
        return m_steering_angle;
    }

    /// @brief Returns the steering function output
    /// @return The steering function output
    float GetSteeringFunctionOutput() const
    {
        return m_output;
    }

    /// @brief Returns the lane mark ratio calculated from the left and right lane mark distances
    /// @return The lane mark ratio
    float GetLaneMarkRatio() const
    {
        if (m_ratio.has_value())
        {
            return m_ratio.value();
        }
        return 0.0f;
    }

    /// @brief Returns the distance from the left lane mark
    /// @return The distance from the left lane mark [m]
    float GetDistanceFromLeftLaneMark() const
    {
        return m_left_distance;
    }

    /// @brief Returns the distance from the right lane mark
    /// @return The distance from the right lane mark [m]
    float GetDistanceFromRightLaneMark() const
    {
        return m_right_distance;
    }

    /// @brief Returns the steering angle values for visualization
    /// @return The steering angle values for visualization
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

    /// @brief Updates the pedal and speed values for visualization
    void UpdateSteeringAngleValues()
    {
        m_steering_angle_values[m_values_offset] = m_steering_angle;
        m_values_offset = (m_values_offset + 1) % m_visualization_arr_size;
    }

private:
    /// @brief Calculates the steering angle based on the ratio of the left and right lane mark distances
    /// @param[in] x The ratio of the left and right lane mark distances
    /// @return The calculated steering angle [deg]
    float CalculateSteeringAngle(float x)
    {
        /* Using Cubic Regression to calculate example steering angle function for the following values
        ┌─────┬─────┐
        │  x  │  y  │
        ├─────┼─────┤
        │ 0.6 │ -30 │
        │ 0.7 │ -20 │
        │ 0.8 │ -10 │
        │ 0.9 │ -2  │
        │ 1   │ 0   │
        │ 1.1 │ +2  │
        │ 1.2 │ +10 │
        │ 1.3 │ +20 │
        │ 1.4 │ +30 │
        └─────┴─────┘
        y = -263.3333 + 707.7778*x - 666.6667*x^2 + 222.2222*x^3
        */
        float angle = -263.3333f + 707.7778f * x - 666.6667f * x * x + 222.2222f * x * x * x;
        return angle;
    }

    float m_left_distance{ 0.0f };                                       ///< Distance between front left rim and left lane mark [m]
    float m_right_distance{ 0.0f };                                      ///< Distance between front right rim and right lane mark [m]
    std::optional<float> m_ratio;                                        ///< Ratio of left and right lanemark distances
    float m_output{ 0.0f };                                              ///< Output calculated from the CalculateSteeringAngle function
    float m_steering_angle{ 0.0f };                                      ///< Steering wheel rotation [deg] [-45,45]
    float m_steering_angle_values[m_visualization_arr_size] = { 0.0f };  ///< [GUI] Array to store the steering angle values for visualization
    int m_values_offset = 0;                                             ///< [GUI] Steering angle values offset
};


/// @brief Example Lane Keeping algorithm where the ego vehicle adjusts the steering to travel within a marked lane
/// @details This algorithm uses a PD controller to calculate the steering angle
class MyPDLaneKeepingAlgorithm : public DrivingAlgorithm
{
public:
    using DrivingAlgorithm::DrivingAlgorithm;

    /// @brief Constructor
    /// @param[in] step_time The time step duration
    MyPDLaneKeepingAlgorithm(aim::sim::time::Duration step_time)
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

                            osi_ground_truth_message = std::make_shared<decltype(msg)>(std::move(msg));
                        });
                    m_sensors[sensor.m_name] = std::move(osi_ground_truth_sensor);
                }
            }
        };
    }

    /// @brief Returns the DriveFunction to be executed in the DriverApplication's PreStep stage
    /// @return The DriveFunction which returns the calculated steering angle
    DriveFunction GetDriveFunction() override
    {
        return [&]()
        {
            m_error = m_left_distance - m_right_distance;

            m_proportional = m_proportional_gain * m_error;
            m_derivative = m_derivative_gain * (m_previous_error - m_error) / m_delta_time;
            m_output = m_proportional + m_derivative;
            std::cout << "Lane Keeping PD output: " << m_output << std::endl;

            m_previous_error = m_error;

            m_steering_angle = std::clamp(m_output, -45.0f, 45.0f);
            return m_steering_angle;
        };
    }

    /// @brief Updates the steering angle values for visualization
    void UpdateSteeringAngleValues()
    {
        m_steering_angle_values[m_values_offset] = m_steering_angle;
        m_values_offset = (m_values_offset + 1) % m_visualization_arr_size;
    }

    /// @brief Returns the steering angle value
    /// @return The steering angle value [deg]
    float GetSteeringAngle() const
    {
        return m_steering_angle;
    }

    /// @brief Returns the distance from the left lane mark
    /// @return The distance from the left lane mark [m]
    float GetDistanceFromLeftLaneMark() const
    {
        return m_left_distance;
    }

    /// @brief Returns the distance from the right lane mark
    /// @return The distance from the right lane mark [m]
    float GetDistanceFromRightLaneMark() const
    {
        return m_right_distance;
    }

    /// @brief Returns the PD controller output
    /// @return The PD controller output
    float GetPDOuput() const
    {
        return m_output;
    }

    /// @brief Returns the steering angle values for visualization
    /// @return The steering angle values for visualization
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

    // The values below are modifiable from the DriverApplication GUI
    float m_proportional_gain{ 100.0f };  ///< Proportional Gain
    float m_derivative_gain{ 0.01f };     ///< Derivative Gain

private:
    float m_left_distance{ 0.0f };   ///< Distance between front left rim and left lane mark [m]
    float m_right_distance{ 0.0f };  ///< Distance between front right rim and right lane mark [m]

    float m_error{ 0.0f };           ///< Difference between setpoint and current output
    float m_previous_error{ 0.0f };  ///< Error in previous iteration

    float m_proportional{ 0.0f };  ///< The variance between the setpoint and the current process value
    float m_derivative{ 0.0f };    ///< The predicted future variance based on previous and current variance

    float m_delta_time{ 0.0f };  ///< The period of time over which the system measurements are sampled and adjusted

    float m_output{ 0.0f };          ///< Output calculated from Proportional term and Derivate Term
    float m_steering_angle{ 0.0f };  ///< Steering wheel rotation [deg]

    float m_steering_angle_values[m_visualization_arr_size];  ///< [GUI] Array to store the steering angle values for visualization
    int m_values_offset = 0;                                  ///< [GUI] Steering angle values offset
};
