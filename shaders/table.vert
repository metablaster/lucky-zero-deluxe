/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

#version 450

// Per-vertex corner of the unit quad shared by all cells
layout(location = 0) in vec2 in_corner;
// Per-instance top-left position, dimensions, color, and cell flags
layout(location = 1) in vec2 in_position;
layout(location = 2) in vec2 in_size;
layout(location = 3) in vec4 in_color;
layout(location = 4) in uint in_flags;

// Converts pixel-space cell coordinates into clip space
layout(push_constant) uniform PushConstants {
    mat4 projection;
} pc;

// Cell data forwarded to the fragment shader; flags are not interpolated
layout(location = 0) out vec4 cell_color;
layout(location = 1) flat out uint cell_flags;
layout(location = 2) out vec2 cell_uv;
layout(location = 3) flat out vec2 cell_size;

void main() {
    // Expand the unit-quad corner into this cell's rectangle and project it
    vec2 position = in_position + in_corner * in_size;
    gl_Position = pc.projection * vec4(position, 0.0, 1.0);
    cell_color = in_color;
    cell_flags = in_flags;
    cell_uv = in_corner;
    cell_size = in_size;
}
