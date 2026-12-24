/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

#version 450

// Per-vertex pixel position, atlas coordinate, and text color
layout(location = 0) in vec2 in_position;
layout(location = 1) in vec2 in_uv;
layout(location = 2) in vec4 in_color;

// Converts pixel-space text positions into clip space
layout(push_constant) uniform PushConstants {
    mat4 projection;
} pc;

// Font-atlas coordinate and text color forwarded to the fragment shader
layout(location = 0) out vec2 uv;
layout(location = 1) out vec4 color;

void main() {
    // Project the glyph vertex and pass its sampling and tint data onward
    gl_Position = pc.projection * vec4(in_position, 0.0, 1.0);
    uv = in_uv;
    color = in_color;
}
