/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#ifndef EXAMPLE_RADAR_CPU_GPU_TYPES
#define EXAMPLE_RADAR_CPU_GPU_TYPES

#ifndef IS_GPU
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x3.hpp>

using uint = glm::uint;
using uvec2 = glm::uvec2;
using uvec3 = glm::uvec3;
using uvec4 = glm::uvec4;
using vec2 = glm::vec2;
using vec3 = glm::vec3;
using vec4 = glm::vec4;
using mat4x3 = glm::mat4x3;
using mat4 = glm::mat4;
#endif

#endif  // EXAMPLE_RADAR_CPU_GPU_TYPES