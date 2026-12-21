#version 450

layout(location = 0) in vec2 in_corner;
layout(location = 1) in vec2 in_position;
layout(location = 2) in vec2 in_size;
layout(location = 3) in vec4 in_color;
layout(location = 4) in uint in_flags;

layout(push_constant) uniform PushConstants {
    mat4 projection;
} pc;

layout(location = 0) out vec4 cell_color;
layout(location = 1) flat out uint cell_flags;

void main() {
    vec2 position = in_position + in_corner * in_size;
    gl_Position = pc.projection * vec4(position, 0.0, 1.0);
    cell_color = in_color;
    cell_flags = in_flags;
}
