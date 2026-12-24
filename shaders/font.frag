/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

#version 450

// Single-channel signed-distance-field font atlas
layout(set = 0, binding = 0) uniform sampler2D sdf_atlas;

// Interpolated atlas coordinate and requested text color
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 color;
// Final glyph color with SDF-derived opacity
layout(location = 0) out vec4 out_color;

void main() {
    // The red channel stores distance from the glyph edge
    float distance = texture(sdf_atlas, uv).r;
    // Use screen-space derivatives to antialias the distance threshold
    float edge_width = max(fwidth(distance), 1.0 / 255.0);
    const float edge = 128.0 / 255.0;
    float coverage = smoothstep(edge - edge_width, edge + edge_width, distance);
    out_color = vec4(color.rgb, color.a * coverage);
}
