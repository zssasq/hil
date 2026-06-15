/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <glm/vec3.hpp>
#include "fmi2TypesPlatform.h"

#include <unordered_map>

class SimpleCar
{
public:
    SimpleCar();

    void DoStep(double time_step);

    void SetValue(fmi2ValueReference id, double value)
    {
        if (auto search = init_valref_to_valref.find(id); search != init_valref_to_valref.end())
        {
            val_refs[search->second] = value;
        }
        else
        {
            val_refs[id] = value;
        }
    }

    double GetValue(fmi2ValueReference id)
    {
        try
        {
            return val_refs.at(id);
        } catch (const std::exception&)
        {
            return 0;
        }
    }

private:
    void SetWheelPositions();

private:
    //Parameters:
    static constexpr double m_max_adh_acc = 10.0;
    static constexpr double m_wheelbase = 2.7;
    static constexpr double m_half_track = 1.61 / 2.0;
    static constexpr double m_wheel_radius = 0.32;
    static constexpr double m_steer_transmission_ratio = 15.0;

    double m_time = 0.0;

    std::unordered_map<fmi2ValueReference, double> val_refs;
    std::unordered_map<fmi2ValueReference, fmi2ValueReference> init_valref_to_valref;
};
