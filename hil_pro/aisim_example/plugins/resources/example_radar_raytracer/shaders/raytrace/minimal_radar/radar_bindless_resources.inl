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
#ifndef RADAR_BINDLESS_RESOURCES
#define RADAR_BINDLESS_RESOURCES

struct RadarTarget
{
    uint object_id;
    uint instance_id;
    vec3 position_m;
    vec3 velocity_mps;
    float power_db;
    float rcs_m2;
    float noise_db;
    bool is_absolute_velocity;
};

struct RadarMaterial
{
    uint object_id;
    uint instance_id;
    float b;
    float s;
    float a_a;
    float a_r;
    float reflection_probability;
};

#define RADAR_ARGS \
    uint acceleration_structure_index; \
    uint particle_less_acceleration_structure_index; \
    uint prev_skinned_vertex_buffer_index; \
    uint current_skinned_vertex_buffer_index; \
    float h_ang_res; \
    float v_ang_res; \
    float power_threshold; \
    float min_range; \
    float max_range; \
    uint max_depth; \
    uint angular_noise_seed; \
    float angular_noise_ev; \
    float angular_noise_stdev; \
    uint dropoff_seed; \
    float dropoff_ratio_for_objects_without_radar_material; \
    float h_ang_fov; \
    float v_ang_fov; \
    uint bindless_indices_uniform_index; \
    uint radar_target_buffer_index; \
    uint radar_material_buffer_index; \
    uint relative_object_velocities_buffer_index;

#define RADAR_TRANSFORM_PARAMS \
    mat4 pom; \
    mat4 inv_pom;

#ifdef IS_GPU

TYPEDEF_ACCELERATION_STRUCTURE(acc_structs)
#define aim_AccelerationStructure uload(acc_structs, acceleration_structure_index)
#define aim_PrecipitationLessAccelerationStructure uload(acc_structs, particle_less_acceleration_structure_index)

TYPEDEF_STORAGE_BUFFER(skinned_vertex_buffer_prev, readwrite, float)
#define skinned_vertex_data_prev uload(skinned_vertex_buffer_prev, prev_skinned_vertex_buffer_index)
TYPEDEF_STORAGE_BUFFER(skinned_vertex_buffer_current, readwrite, float)
#define skinned_vertex_data_current uload(skinned_vertex_buffer_current, current_skinned_vertex_buffer_index)

TYPEDEF_SCALAR_STORAGE_BUFFER(radar_target_buffer, readwrite, RadarTarget)
#define radar_targets uload_array(radar_target_buffer, radar_target_buffer_index)

TYPEDEF_SCALAR_STORAGE_BUFFER(radar_material_buffer, readonly, RadarMaterial)
#define radar_materials uload_array(radar_material_buffer, radar_material_buffer_index)

TYPEDEF_SCALAR_STORAGE_BUFFER(relative_object_velocities_buffer, readonly, vec3)
#define relative_object_velocities uload_array(relative_object_velocities_buffer, relative_object_velocities_buffer_index)

#endif // IS_GPU
#endif // RADAR_BINDLESS_RESOURCES