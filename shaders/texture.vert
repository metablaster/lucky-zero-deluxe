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

    // Emit clip-space position and matching texture coordinate
    gl_Position = vec4(pos, 0.0, 1.0);
    uv = c;
}
