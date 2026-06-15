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

#extension GL_EXT_nonuniform_qualifier : require

/// If this shader file was added with the p:// protocol, then this statement will
/// refer to p://raytrace/minimal_radar/raycommon.glsl
#include "raytrace/minimal_radar/raycommon.glsl"
/// If this shader was added with the file protocol and we want to include
/// the next shader from the same directory
/// #include "raycommon.glsl"
/// works. Given the directory structure in the example, this is equivalent with:
/// #include "../minimal_radar/raycommon.glsl"
/// #include "../../raytrace/minimal_radar/raycommon.glsl"

layout(location = 0) rayPayloadInEXT RayPayload prd;

void main()
{
}