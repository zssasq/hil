/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/sensors/common/interface/i_sensor.h>
#include "aimotive/simulator/sensors/osi_ground_truth/interface/osi_ground_truth_sensor_messages.h"

#include <optional>

#include <glm/glm.hpp>

using InitFunction = std::function<void()>;
using DriveFunction = std::function<float()>;

/// @brief Algorithm interface which can be used to create new driving algorithms
class DrivingAlgorithm
{
public:
    /// @brief Virtual destructor
    virtual ~DrivingAlgorithm() = default;

    /// @brief Returns the InitFunction which initializes the driving algorithm
    /// @return The InitFunction to be executed in the DriverApplication's PreStart stage
    virtual InitFunction GetInitFunction()
    {
        return []() {};
    }

    /// @brief Returns the DriveFunction (which is a driving action) to be executed in the DriverApplication's PreStep stage
    /// @return The DriveFunction which returns the steering angle or throttle value
    virtual DriveFunction GetDriveFunction()
    {
        return []() { return 0.f; };
    }

    /// @brief Sets the ego vehicle proxy
    /// @param[in] ego Ego vehicle proxy
    void SetEgoVehicle(aim::sim::ego_vehicle::interface::EgoVehicleProxy* ego)
    {
        m_ego = ego;
    }

    std::shared_ptr<aim::sim::sensors::osi_ground_truth::interface::SensorCapture> osi_ground_truth_message;  ///< OSI ground truth message
    static constexpr size_t m_visualization_arr_size = 100;                                                   ///< Size of the visualization array

protected:
    /// @brief Calculates the ego speed based on the position change of the ego vehicle
    /// @param[in] msg OSI ground truth message
    /// @param[in] delta_time Time between the current and previous update
    /// @return Ego speed [m/s]
    float CalculateEgoSpeed(aim::sim::sensors::osi_ground_truth::interface::SensorCapture& msg, float delta_time)
    {
        float velocity = 0.0f;
        if (!m_previous_position.has_value())
        {
            for (const auto& object : msg.m_moving_objects)
            {
                if (object.m_id == msg.m_host_vehicle_id)
                {
                    m_previous_position = aim::sim::api::float3{ object.m_base.m_position.x, object.m_base.m_position.y, object.m_base.m_position.z };
                }
            }
        }

        if (m_previous_position.has_value())
        {
            for (const auto& object : msg.m_moving_objects)
            {
                if (object.m_id == msg.m_host_vehicle_id)
                {
                    float current_x = object.m_base.m_position.x;
                    float current_y = object.m_base.m_position.y;
                    float current_z = object.m_base.m_position.z;

                    float distance = static_cast<float>(std::sqrt(
                        std::pow(current_x - m_previous_position->x, 2) + std::pow(current_y - m_previous_position->y, 2)
                        + std::pow(current_z - m_previous_position->z, 2)));
                    velocity = distance / delta_time;

                    m_previous_position = aim::sim::api::float3{ current_x, current_y, current_z };
                }
            }
        }
        return velocity;
    }

    /// @brief Calculates the distance between the front wheel and the lane marks
    /// @param[in] msg OSI ground truth message
    /// @return Pair of distances to the left and right lane marks [m]
    std::pair<float, float> CalculateLaneMarkDistances(aim::sim::sensors::osi_ground_truth::interface::SensorCapture& msg)
    {
        std::vector<uint64_t> left_boundary_ids;
        std::vector<uint64_t> right_boundary_ids;
        right_boundary_ids.clear();
        left_boundary_ids.clear();

        for (const auto& lane : msg.m_lane)
        {
            if (lane.m_classification.m_is_host_vehicle_lane)
            {
                for (const auto& boundary_id : lane.m_classification.m_right_lane_boundary_id)
                {
                    right_boundary_ids.push_back(boundary_id);
                }
                for (const auto& boundary_id : lane.m_classification.m_left_lane_boundary_id)
                {
                    left_boundary_ids.push_back(boundary_id);
                }
                break;
            }
        }

        for (const auto& moving_object : msg.m_moving_objects)
        {
            if (moving_object.m_id == msg.m_host_vehicle_id)
            {
                float min_distance_left = std::numeric_limits<float>::max();
                float min_distance_right = std::numeric_limits<float>::max();
                for (const auto& lane_boundary : msg.m_lane_boundary)
                {
                    if (std::find(left_boundary_ids.begin(), left_boundary_ids.end(), lane_boundary.m_id) != left_boundary_ids.end())
                    {
                        glm::vec3 wheel_position = glm::vec3(
                            moving_object.m_vehicle_attributes.m_wheel_data[1].m_position.x, moving_object.m_vehicle_attributes.m_wheel_data[1].m_position.y,
                            moving_object.m_vehicle_attributes.m_wheel_data[1].m_position.z);
                        for (size_t i = 0; i < lane_boundary.m_boundary_line.size() - 1; ++i)
                        {
                            glm::vec3 start = glm::vec3(
                                lane_boundary.m_boundary_line[i].m_position.x, lane_boundary.m_boundary_line[i].m_position.y,
                                lane_boundary.m_boundary_line[i].m_position.z);
                            glm::vec3 end = glm::vec3(
                                lane_boundary.m_boundary_line[i + 1].m_position.x, lane_boundary.m_boundary_line[i + 1].m_position.y,
                                lane_boundary.m_boundary_line[i + 1].m_position.z);
                            glm::vec3 start_to_wheel = wheel_position - start;
                            glm::vec3 start_to_end = end - start;

                            float dot_product = glm::dot(start_to_wheel, start_to_end);
                            float line_segment_length_squared = glm::dot(start_to_end, start_to_end);
                            float distance;
                            if (dot_product <= 0)
                            {
                                distance = glm::length(start_to_wheel);
                            }
                            else if (dot_product >= line_segment_length_squared)
                            {
                                distance = glm::length(wheel_position - end);
                            }
                            else
                            {
                                float t = dot_product / line_segment_length_squared;
                                glm::vec3 projection = start + t * start_to_end;
                                distance = glm::length(wheel_position - projection);
                            }

                            // Determine the side of the line segment on which the wheel lies
                            glm::vec3 cross_product = glm::cross(start_to_end, start_to_wheel);
                            if (cross_product.z > 0)
                            {
                                distance = -distance;
                            }

                            if (std::abs(distance) < std::abs(min_distance_left))
                            {
                                min_distance_left = distance;
                            }
                        }
                    }

                    if (std::find(right_boundary_ids.begin(), right_boundary_ids.end(), lane_boundary.m_id) != right_boundary_ids.end())
                    {
                        glm::vec3 wheel_position = glm::vec3(
                            moving_object.m_vehicle_attributes.m_wheel_data[0].m_position.x, moving_object.m_vehicle_attributes.m_wheel_data[0].m_position.y,
                            moving_object.m_vehicle_attributes.m_wheel_data[0].m_position.z);
                        for (size_t i = 0; i < lane_boundary.m_boundary_line.size() - 1; ++i)
                        {
                            glm::vec3 start = glm::vec3(
                                lane_boundary.m_boundary_line[i].m_position.x, lane_boundary.m_boundary_line[i].m_position.y,
                                lane_boundary.m_boundary_line[i].m_position.z);
                            glm::vec3 end = glm::vec3(
                                lane_boundary.m_boundary_line[i + 1].m_position.x, lane_boundary.m_boundary_line[i + 1].m_position.y,
                                lane_boundary.m_boundary_line[i + 1].m_position.z);
                            glm::vec3 start_to_wheel = wheel_position - start;
                            glm::vec3 start_to_end = end - start;

                            float dot_product = glm::dot(start_to_wheel, start_to_end);
                            float line_segment_length_squared = glm::dot(start_to_end, start_to_end);
                            float distance;
                            if (dot_product <= 0)
                            {
                                distance = glm::length(start_to_wheel);
                            }
                            else if (dot_product >= line_segment_length_squared)
                            {
                                distance = glm::length(wheel_position - end);
                            }
                            else
                            {
                                float t = dot_product / line_segment_length_squared;
                                glm::vec3 projection = start + t * start_to_end;
                                distance = glm::length(wheel_position - projection);
                            }

                            // Determine the side of the line segment on which the wheel lies
                            glm::vec3 cross_product = glm::cross(start_to_end, start_to_wheel);
                            if (cross_product.z < 0)
                            {
                                distance = -distance;
                            }

                            if (std::abs(distance) < std::abs(min_distance_right))
                            {
                                min_distance_right = distance;
                            }
                        }
                    }
                }
                return std::make_pair(min_distance_left, min_distance_right);
            }
        }
        return std::make_pair(0.0f, 0.0f);
    }

    aim::sim::ego_vehicle::interface::EgoVehicleProxy* m_ego = nullptr;                               ///< Ego vehicle proxy
    std::map<std::string, std::unique_ptr<aim::sim::sensors::common::interface::ISensor>> m_sensors;  ///< Sensors used by the driving algorithm

    std::optional<aim::sim::api::float3> m_previous_position;  ///< Previous position of the ego vehicle used to calculate speed
};


/// @brief Lane monitor for tracking the current lane index, used by the ACC and Lane Change algorithm
class LaneMonitor
{
public:
    /// @brief Returns the current lane index
    /// @return Current lane index
    int32_t GetCurrentLaneIndex() const
    {
        return m_current_lane_index;
    }

    /// @brief Increases the current lane index
    void IncreaseLaneIndex()
    {
        m_current_lane_index++;
    }

    /// @brief Decreases the current lane index
    void DecreaseLaneIndex()
    {
        m_current_lane_index--;
    }

private:
    int32_t m_current_lane_index = 0;  ///< Current lane index
};
