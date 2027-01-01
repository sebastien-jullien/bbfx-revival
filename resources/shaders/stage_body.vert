#version 330 core
#include <stage_body.glsl>
uniform mat4 worldViewProj;
uniform mat4 world;
out vec3 vPlace;
out vec3 vOwn;
out vec3 vNormal;
out vec2 vUv;
void main() {
    vec4 at = vec4(placed(), 1.0);
    gl_Position = worldViewProj * at;
    vPlace = (world * at).xyz;
    vOwn = vertex.xyz * metre;
    vNormal = mat3(world) * rotated(uv2, normal);
    vUv = uv0;
}
