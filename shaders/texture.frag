/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

#version 450

// Texture bound by the renderer for the chip image
layout(set = 0, binding = 0) uniform sampler2D tex;

// Interpolated texture coordinate from the vertex shader
layout(location = 0) in vec2 uv;
// Sampled texture color sent to the framebuffer
layout(location = 0) out vec4 outColor;

void main() {
    // Sample the chip texture at this fragment's UV coordinate
    outColor = texture(tex, uv);
}
