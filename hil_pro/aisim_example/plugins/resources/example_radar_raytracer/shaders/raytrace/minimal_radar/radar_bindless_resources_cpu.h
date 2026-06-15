/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#ifndef EXAMPLE_RADAR_BINDLESS_RESOURCES_CPU
#define EXAMPLE_RADAR_BINDLESS_RESOURCES_CPU

namespace example::resources::example_radar_raytracer::shader {
#include "raytrace/minimal_radar/cpu_gpu_types.h"
#include "raytrace/minimal_radar/radar_bindless_resources.inl"
struct RadarArgs
{
    RADAR_ARGS
};

struct RadarTransformParams
{
    RADAR_TRANSFORM_PARAMS
};
}

#endif  // EXAMPLE_RADAR_BINDLESS_RESOURCES_CPU