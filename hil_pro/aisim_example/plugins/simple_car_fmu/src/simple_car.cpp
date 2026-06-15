/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "simple_car.h"
#include "value_reference_ids.h"

#include <glm/glm.hpp>
#include <glm/gtx/vector_angle.hpp>
#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>


SimpleCar::SimpleCar()
{
    init_valref_to_valref = { { CHASSIS_INITIAL_POSITION_X, CHASSIS_POSITION_X },
                              { CHASSIS_INITIAL_POSITION_Y, CHASSIS_POSITION_Y },
                              { CHASSIS_INITIAL_POSITION_Z, CHASSIS_POSITION_Z },
                              { CHASSIS_INITIAL_YAW_ANGLE, CHASSIS_YAW_ANGLE },
                              { CHASSIS_INITIAL_ROLL_ANGLE, CHASSIS_ROLL_ANGLE },
                              { CHASSIS_INITIAL_PITCH_ANGLE, CHASSIS_PITCH_ANGLE },
                              { CHASSIS_INITIAL_SPEED, CHASSIS_SPEED } };
}

void SimpleCar::DoStep(const double time_step)
{
    const double wheel_angle = val_refs[STEERING_ANGLE] / m_steer_transmission_ratio;
    const double curvature = wheel_angle / m_wheelbase;
    const double yaw_rate = curvature * val_refs[CHASSIS_SPEED];
    val_refs[CHASSIS_LATERAL_ACCELERATION] = yaw_rate * val_refs[CHASSIS_SPEED];
    if (val_refs[BRAKE_PEDAL_POSITION] < 0.0)
    {
        val_refs[CHASSIS_LONGITUDINAL_ACCELERATION] = val_refs[BRAKE_PEDAL_POSITION] * m_max_adh_acc;
    }
    else if (val_refs[GAS_PEDAL_POSITION] > 0.0)
    {
        val_refs[CHASSIS_LONGITUDINAL_ACCELERATION] = val_refs[GAS_PEDAL_POSITION] * m_max_adh_acc;
    }
    else
    {
        val_refs[CHASSIS_LONGITUDINAL_ACCELERATION] = 0.0;
    }

    {
        const double displacement = val_refs[CHASSIS_SPEED] * time_step;

        val_refs[CHASSIS_POSITION_X] += displacement * cos(val_refs[CHASSIS_YAW_ANGLE]);
        val_refs[CHASSIS_POSITION_Y] += displacement * sin(val_refs[CHASSIS_YAW_ANGLE]);

        const double new_chassis_z = val_refs[RT_WHEEL_REAR_LEFT_POS_Z] + m_wheel_radius;
        if (std::abs(val_refs[CHASSIS_POSITION_Z] - new_chassis_z) < m_wheel_radius * 2)
        {
            val_refs[CHASSIS_POSITION_Z] = new_chassis_z;
        }
    }

    val_refs[CHASSIS_PITCH_ANGLE] = glm::asin((val_refs[RT_WHEEL_REAR_LEFT_POS_Z] - val_refs[RT_WHEEL_FRONT_LEFT_POS_Z]) / m_wheelbase);

    val_refs[CHASSIS_YAW_ANGLE] += yaw_rate * time_step;

    val_refs[CHASSIS_SPEED] += val_refs[CHASSIS_LONGITUDINAL_ACCELERATION] * time_step;
    val_refs[CHASSIS_SPEED] = std::max(val_refs[CHASSIS_SPEED], 0.0);

    val_refs[WHEEL_ROTATION_SPEED] = val_refs[CHASSIS_SPEED] / m_wheel_radius;
    val_refs[WHEEL_ANGULAR_POSITION] += val_refs[WHEEL_ROTATION_SPEED] * time_step;
    SetWheelPositions();

    m_time += time_step;
}

void SimpleCar::SetWheelPositions()
{
    const double sina = -sin(val_refs[CHASSIS_YAW_ANGLE]);
    const double cosa = cos(val_refs[CHASSIS_YAW_ANGLE]);
    const double dx_left_right = m_half_track * sina;
    const double dy_left_right = m_half_track * cosa;
    const double dx_front_rear = m_wheelbase * cosa;
    const double dy_front_rear = m_wheelbase * sina;

    double new_rear_wheel_z = val_refs[CHASSIS_POSITION_Z];
    if (std::abs(val_refs[CHASSIS_POSITION_Z] - val_refs[RT_WHEEL_REAR_LEFT_POS_Z] + m_wheel_radius) < m_wheel_radius * 2)
    {
        new_rear_wheel_z = val_refs[RT_WHEEL_REAR_LEFT_POS_Z] + m_wheel_radius;
    }

    double new_front_wheel_z = val_refs[CHASSIS_POSITION_Z];
    if (std::abs(val_refs[CHASSIS_POSITION_Z] - val_refs[RT_WHEEL_FRONT_LEFT_POS_Z] + m_wheel_radius) < m_wheel_radius * 2)
    {
        new_front_wheel_z = val_refs[RT_WHEEL_FRONT_LEFT_POS_Z] + m_wheel_radius;
    }

    val_refs[WHEEL_FRONT_LEFT_X] = val_refs[CHASSIS_POSITION_X] + dx_left_right + dx_front_rear;
    val_refs[WHEEL_FRONT_LEFT_Y] = val_refs[CHASSIS_POSITION_Y] + dy_left_right - dy_front_rear;
    val_refs[WHEEL_FRONT_LEFT_Z] = new_front_wheel_z;

    val_refs[WHEEL_FRONT_RIGHT_X] = val_refs[CHASSIS_POSITION_X] - dx_left_right + dx_front_rear;
    val_refs[WHEEL_FRONT_RIGHT_Y] = val_refs[CHASSIS_POSITION_Y] - dy_left_right - dy_front_rear;
    val_refs[WHEEL_FRONT_RIGHT_Z] = new_front_wheel_z;

    val_refs[WHEEL_REAR_LEFT_X] = val_refs[CHASSIS_POSITION_X] + dx_left_right;
    val_refs[WHEEL_REAR_LEFT_Y] = val_refs[CHASSIS_POSITION_Y] + dy_left_right;
    val_refs[WHEEL_REAR_LEFT_Z] = new_rear_wheel_z;

    val_refs[WHEEL_REAR_RIGHT_X] = val_refs[CHASSIS_POSITION_X] - dx_left_right;
    val_refs[WHEEL_REAR_RIGHT_Y] = val_refs[CHASSIS_POSITION_Y] - dy_left_right;
    val_refs[WHEEL_REAR_RIGHT_Z] = new_rear_wheel_z;
}
