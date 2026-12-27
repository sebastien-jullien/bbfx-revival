#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <text.glsl>
uniform mat4 worldViewProj;
void main() {
    vec3 at, n;
    placeLetter(at, n);
    gl_Position = worldViewProj * vec4(at, 1.0);
}
