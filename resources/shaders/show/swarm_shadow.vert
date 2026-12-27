#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <swarm.glsl>
uniform mat4 worldViewProj;
void main() {
    vec3 at, n, own;
    vec4 tint;
    placeCopy(at, n, own, tint);
    gl_Position = worldViewProj * vec4(at, 1.0);
}
