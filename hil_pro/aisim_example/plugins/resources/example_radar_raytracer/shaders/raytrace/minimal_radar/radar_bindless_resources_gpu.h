/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#ifndef EXAMPLE_RADAR_BINDLESS_RESOURCES_GPU
#define EXAMPLE_RADAR_BINDLESS_RESOURCES_GPU

#include "shader://raytrace/bindless_resources_gpu.h"
#include "raytrace/minimal_radar/radar_bindless_resources.inl"

TYPEDEF_ARGS({ RADAR_ARGS })
TYPEDEF_STREAM_BLOCK(0, { BINDLESS_RESOURCES_MEMBERS })
TYPEDEF_STREAM_BLOCK(1, { RADAR_TRANSFORM_PARAMS })

#endif  // EXAMPLE_RADAR_BINDLESS_RESOURCES_GPU