#version 450

// Color and per-cell flags received from the vertex shader.
layout(location = 0) in vec4 cell_color;
layout(location = 1) flat in uint cell_flags;
// Final color written for this fragment.
layout(location = 0) out vec4 out_color;

void main() {
    out_color = cell_color;

    // Brighten hovered or winning cells (flag bits 0 and 1).
    if ((cell_flags & 3u) != 0u) {
        out_color.rgb = mix(out_color.rgb, vec3(1.0), 0.2);
    }
}
