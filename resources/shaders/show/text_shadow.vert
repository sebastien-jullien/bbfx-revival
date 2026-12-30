#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <text.glsl>
uniform mat4 worldViewProj;
flat out vec2 vBand;
out float vHigh;
void main() {
    vec3 at, n;
    placeLetter(at, n);
    at += placeCopy(vBand);
    vHigh = vertex.y;
    gl_Position = worldViewProj * vec4(at, 1.0);
}
