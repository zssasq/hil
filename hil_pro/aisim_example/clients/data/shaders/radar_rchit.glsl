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
#include "toolchain_shader_relative://raytrace/minimal_radar/radar_bindless_resources_gpu.h"
#include "toolchain_shader_relative://raytrace/minimal_radar/raycommon.glsl"
#include "shader://raytrace/geometry_funcs.glsl"

hitAttributeEXT vec2 attribs;

layout(location = 0) rayPayloadInEXT RayPayload prd;

void main()
{
    prd.geometry_idx = aim_GeometryIndex;
    prd.hit_T = gl_HitTEXT;

    const uvec3 primitive = AimGetTrianglePrimitive(aim_GeometryIndex, gl_PrimitiveID);
    const vec3 barycentrics = vec3(1.0 - attribs.x - attribs.y, attribs.x, attribs.y);
    vec3 object_normal = AimGetGeometryToObject(aim_GeometryIndex) * vec4(GetGeometryNormal(aim_GeometryIndex, primitive, barycentrics),0.0);
    prd.world_normal = gl_ObjectToWorldEXT * vec4(object_normal, 0.0);
}
