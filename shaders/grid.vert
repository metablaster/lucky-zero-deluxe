#version 450

layout(location = 0) in vec2 in_corner;
layout(location = 1) in vec2 in_position;
layout(location = 2) in vec2 in_size;
layout(location = 3) in vec4 in_color;
layout(location = 4) in uint in_flags;
layout(location = 5) in int in_number;

layout(push_constant) uniform PushConstants {
    mat4 projection;
} pc;

layout(location = 0) out vec4 cell_color;
layout(location = 1) flat out uint cell_flags;
layout(location = 2) flat out int cell_number;
layout(location = 3) flat out vec2 cell_size;
layout(location = 4) out vec2 cell_uv;

void main() {
    vec2 position = in_position + in_corner * in_size;
    gl_Position = pc.projection * vec4(position, 0.0, 1.0);
    cell_color = in_color;
    cell_flags = in_flags;
    cell_number = in_number;
    cell_size = in_size;
    cell_uv = in_corner;
}
