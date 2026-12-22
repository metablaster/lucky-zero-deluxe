#version 450

layout(location = 0) in vec4 cell_color;
layout(location = 1) flat in uint cell_flags;
layout(location = 0) out vec4 out_color;

void main() {
    out_color = cell_color;

    if ((cell_flags & 3u) != 0u) {
        out_color.rgb = mix(out_color.rgb, vec3(1.0), 0.2);
    }
}
