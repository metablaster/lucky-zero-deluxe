/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

#version 450

// Rectangle bounds supplied by the renderer in normalized device coordinates.
layout(push_constant) uniform PushConstants {
    vec4 rect; // x0, y0, x1, y1 in NDC
    float rotation; // Clockwise on screen, in radians
    float aspect; // Framebuffer width / height
} pc;

// Texture coordinates passed to the fragment shader
layout(location = 0) out vec2 uv;

void main() {
    // Two triangles forming the quad, indexed by gl_VertexIndex
    const vec2 corners[6] = vec2[](
        vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(0.0, 1.0),
        vec2(0.0, 1.0), vec2(1.0, 0.0), vec2(1.0, 1.0));

    // Select this vertex's unit-square corner and map it into the target rectangle
    vec2 c = corners[gl_VertexIndex];
    vec2 pos = mix(pc.rect.xy, pc.rect.zw, c);

    vec2 center = (pc.rect.xy + pc.rect.zw) * 0.5;
    vec2 pixel_space = (pos - center) * vec2(pc.aspect, 1.0);
    float cos_rotation = cos(pc.rotation);
    float sin_rotation = sin(pc.rotation);
    pixel_space = vec2(
        cos_rotation * pixel_space.x - sin_rotation * pixel_space.y,
        sin_rotation * pixel_space.x + cos_rotation * pixel_space.y);
    pos = center + pixel_space / vec2(pc.aspect, 1.0);

    // Emit clip-space position and matching texture coordinate
    gl_Position = vec4(pos, 0.0, 1.0);
    uv = c;
}
