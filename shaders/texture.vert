#version 450

layout(push_constant) uniform PushConstants {
    vec4 rect; // x0, y0, x1, y1 in NDC
} pc;

layout(location = 0) out vec2 uv;

void main() {
    const vec2 corners[6] = vec2[](
        vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(0.0, 1.0),
        vec2(0.0, 1.0), vec2(1.0, 0.0), vec2(1.0, 1.0));
    vec2 c = corners[gl_VertexIndex];
    vec2 pos = mix(pc.rect.xy, pc.rect.zw, c);
    gl_Position = vec4(pos, 0.0, 1.0);
    uv = c;
}
