///
/// @copyright
///     Copyright (c) aiMotive Kft. 2022
///
///     The intellectual and technical concepts and implementations contained herein (including
///     data structures, algorithms and essential business logic developed by aiMotive Kft.) are
///     proprietary to aiMotive Kft., and may be covered by patents, and/or copyright law. This
///     hardware or software is protected by trade secret, confidential business secret and as a general
///     principle must be treated as confidential information.
///
///     You may not use this hardware or software without specific prior written permission obtained from
///     aiMotive Kft.
///
///     Access to this hardware or software is hereby forbidden to anyone except for Contracted
///     Partners who have prior signed License Agreement, or Confidentiality, Non-Disclosure
///     Agreements or any other equivalent Agreements explicitly covering such access and use.
///
///     UNLESS OTHERWISE AGREED, THIS HARDWARE OR SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
///     WARRANTIES, INCLUDING - BUT NOT LIMITED TO - THE IMPLIED WARRANTIES OF MERCHANTABILITY
///     AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
///
#include "raytrace/minimal_radar/radar_bindless_resources_gpu.h"
#include "raytrace/minimal_radar/raycommon.glsl"
#include "shader://raytrace/random.glsl"

layout(location = 0) rayPayloadEXT RayPayload prd;

void AddAngularNoise(inout vec2 azimuth_elevation, float angular_noise_ev, float angular_noise_stdev, uvec4 rng_state)
{
    float u1 = rand(rng_state);
    float u2 = rand(rng_state);
    vec2 angular_noise = gaussian_noise_2D(angular_noise_ev, angular_noise_stdev, u1, u2);
    azimuth_elevation.x += angular_noise.x;
    azimuth_elevation.y += angular_noise.y;
}

vec2 CartesianToPolar(vec3 xyz)
{
    float phi = atan(xyz.y, xyz.x);
    float theta = asin(xyz.z / length(xyz));
    return vec2(theta, phi);
}

void main()
{
    uint azimuth_idx = gl_LaunchIDEXT.x;
    uint elevation_idx = gl_LaunchIDEXT.y;
    const uint idx = azimuth_idx + elevation_idx * gl_LaunchSizeEXT.x;

    vec2 azimuth_elevation = vec2(float(azimuth_idx) * h_ang_res - h_ang_fov*0.5, float(elevation_idx) * v_ang_res - v_ang_fov*0.5);

    if(angular_noise_stdev > 0.0)
    {
        uvec4 rng_state = initRNG(uvec2(azimuth_idx, elevation_idx), angular_noise_seed);
        AddAngularNoise(azimuth_elevation, angular_noise_ev, angular_noise_stdev, rng_state);
    }

    float phi = azimuth_elevation.x * PI / 180.0f;
    float theta = azimuth_elevation.y * PI / 180.0f;

    float costheta = cos(theta);
    float sintheta = sin(theta);

    const vec4 world_sensor_origin = pom * vec4(0.0, 0.0, 0.0, 1.0);
    vec4 origin = world_sensor_origin;
    const vec3 sensor_ray_dir = vec3(costheta * cos(phi), costheta * sin(phi), sintheta);
    vec4 direction = pom * vec4(sensor_ray_dir, 0.0f);

    const uint  rayFlags = gl_RayFlagsNoOpaqueEXT;

    RadarTarget target;
    target.object_id = UINT_MAX;

    uint depth = 0;
    float distance = 0.0f;
    while (depth < max_depth)
    {
        prd.geometry_idx = ~0;
        prd.hit_T = -1.0f;
        traceRayEXT(aim_PrecipitationLessAccelerationStructure, // acceleration structure
                    rayFlags,                                   // rayFlags
                    0xFF,                                       // cullMask
                    aim_SbtRecordOffset,                        // sbtRecordOffset
                    aim_SbtRecordStride,                        // sbtRecordStride
                    0,                                          // missIndex
                    origin.xyz,                                 // ray origin
                    min_range,                                  // ray min range
                    direction.xyz,                              // ray direction
                    max_range,                                  // ray max range
                    0                                           // payload (location = 0)
        );
        depth++;
        if (prd.hit_T > 0.0f)
        {
            RadarMaterial rm = radar_materials[prd.geometry_idx];
            distance += prd.hit_T;
            vec3 sensor_pos = sensor_ray_dir * distance;

            vec3 world_position = origin.xyz + prd.hit_T * direction.xyz;

            vec4 sensor_target_dir = inv_pom * vec4(normalize(world_position - world_sensor_origin.xyz), 0.0f);
            vec2 sensor_target_dir_polar = CartesianToPolar(sensor_target_dir.xyz);

            bool is_target_dropped = false;

            if (abs(sensor_target_dir_polar.y) > h_ang_fov*0.5f*PI/180.0f || abs(sensor_target_dir_polar.x) > v_ang_fov*0.5f*PI/180.0f)
            {
                is_target_dropped = true;
            }

            uvec4 rng_state = initRNG(uvec2(azimuth_idx, elevation_idx), dropoff_seed);
            {
                const bool self_intersect = target.object_id == rm.object_id;
                if (!is_target_dropped && (depth == 1 || !self_intersect))
                {
                    target.position_m = sensor_pos;
                    target.velocity_mps = relative_object_velocities[prd.geometry_idx];
                    target.is_absolute_velocity = false;
                    target.power_db = 50.0;
                    target.rcs_m2 = 0.0;
                    target.noise_db = 0.0;
                    target.object_id = rm.object_id;
                    if (rm.b > 0.0)
                    {
                        target.object_id = rm.object_id;
                        target.instance_id = rm.instance_id;
                        float angular_attenuation = (PI - abs(atan(sensor_pos.y / sensor_pos.x))) - PI*0.5;
                        float radial_attenutation = (sensor_pos.x*sensor_pos.x + sensor_pos.y*sensor_pos.y);
                        radial_attenutation = 1.0 / (radial_attenutation*radial_attenutation);
                        target.power_db = 10.0 * log(rm.s * pow(angular_attenuation, rm.a_a) * pow(radial_attenutation, rm.a_r) + rm.b) / log(10.0);
                    }
                    else
                    {
                        float dropoff = rand(rng_state);
                        target.object_id = dropoff > dropoff_ratio_for_objects_without_radar_material ? rm.object_id : UINT_MAX;
                    }
                }
            }

            if (target.object_id != UINT_MAX && rm.b > 0.0 && rand(rng_state) < rm.reflection_probability && depth < max_depth)
            {
                origin.xyz = world_position + prd.world_normal*0.0001f;
                direction.xyz = reflect(direction.xyz, prd.world_normal);
            }
            else
            {
                break;
            }
        }
    }
    radar_targets[idx] = target;
}
