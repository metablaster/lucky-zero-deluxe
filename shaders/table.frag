/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

#version 450

// Cell background color and per-cell flags supplied by the vertex shader
layout(location = 0) in vec4 cell_color; // Base RGBA color of the current cell
layout(location = 1) flat in uint cell_flags; // Hover, win, and marker bits; not interpolated
layout(location = 2) in vec2 cell_uv; // Position across the quad, from (0, 0) to (1, 1)
layout(location = 3) flat in vec2 cell_size; // Cell dimensions in framebuffer pixels
layout(location = 0) out vec4 out_color; // Final RGBA color written to the framebuffer

const float DIAMOND_SIDE_LENGTH_RATIO = 0.70; // Side length / shorter cell dimension
const float DIAMOND_WIDTH_TO_HEIGHT = 2.2; // Horizontal / vertical diagonal ratio
const float DIAMOND_BORDER_PIXELS = 1.0; // White rim thickness in pixels
const float HIGHLIGHT_BLEND = 0.2; // White blend for hovered and winning colors
const uint RED_DIAMOND_FLAG = 1u << 2u; // Red marker bit; matches CellFlags::RedDiamond
const uint BLACK_DIAMOND_FLAG = 1u << 3u; // Black marker bit; matches CellFlags::BlackDiamond

void main() {
    out_color = cell_color; // Start with the cell background

    bool is_highlighted = (cell_flags & 3u) != 0u; // Bits 0 and 1 mean hovered or winning

    // Apply the same highlight blend used by the diamond fill
    if (is_highlighted) {
        out_color.rgb = mix(out_color.rgb, vec3(1.0), HIGHLIGHT_BLEND); // Blend background toward white
    }

    bool is_red_diamond = (cell_flags & RED_DIAMOND_FLAG) != 0u; // Check for a red diamond
    bool is_black_diamond = (cell_flags & BLACK_DIAMOND_FLAG) != 0u; // Check for a black diamond
    if (is_red_diamond || is_black_diamond) {
        float side_length = min(cell_size.x, cell_size.y) * DIAMOND_SIDE_LENGTH_RATIO; // Scale to the shorter cell dimension
        float aspect_factor = sqrt(1.0 + DIAMOND_WIDTH_TO_HEIGHT * DIAMOND_WIDTH_TO_HEIGHT); // Convert side to half-diagonals
        float half_height = side_length / aspect_factor; // Half of the vertical diagonal
        float half_width = half_height * DIAMOND_WIDTH_TO_HEIGHT; // Half of the horizontal diagonal
        vec2 half_size = vec2(half_width, half_height); // Store both half-diagonals for the shape calculations
        vec2 point_from_center = abs(cell_uv - vec2(0.5)) * cell_size; // Pixel offset from the cell center

        // Signed distance to the diamond edge: negative inside and positive outside
        float diamond_distance =
            (point_from_center.x / half_size.x + point_from_center.y / half_size.y - 1.0) /
            length(vec2(1.0 / half_size.x, 1.0 / half_size.y));
        float antialias_width = fwidth(diamond_distance); // Estimate a smooth one-pixel edge
        float coverage = 1.0 - smoothstep(-antialias_width, antialias_width, diamond_distance); // Fade the outer edge

        // Mark pixels within the configured distance of the edge as the white rim
        float border = smoothstep(
            -DIAMOND_BORDER_PIXELS - antialias_width,
            -DIAMOND_BORDER_PIXELS + antialias_width,
            diamond_distance);
        vec3 fill_color = is_red_diamond ? vec3(0.70, 0.02, 0.03) : vec3(0.0); // Red or black interior
        if (is_highlighted) {
            fill_color = mix(fill_color, vec3(1.0), HIGHLIGHT_BLEND); // Match the cell's hover/win highlight
        }

        vec3 diamond_color = mix(fill_color, vec3(1.0), border); // Blend the fill into the white rim
        out_color.rgb = mix(out_color.rgb, diamond_color, coverage); // Composite the diamond over the cell
    }
}
