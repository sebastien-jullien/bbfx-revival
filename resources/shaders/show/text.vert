#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <text.glsl>
uniform mat4 worldViewProj;
uniform mat4 world;
out vec3 vPlace;
out vec3 vOwn;
out vec3 vNormal;
out vec2 vUv;
out vec4 vTint;
out vec2 vTip;
flat out vec2 vCell;
flat out vec2 vBand;             // from where to where this slice keeps the letters
out float vHigh;
void main() {
    vec3 at, n;
    placeLetter(at, n);
    at += placeCopy(vBand);
    vHigh = vertex.y;
    gl_Position = worldViewProj * vec4(at, 1.0);
    vPlace = (world * vec4(at, 1.0)).xyz;
    vOwn = vertex.xyz * length(world[0].xyz);
    vNormal = transpose(inverse(mat3(world))) * n;
    vUv = uv0;
    vTint = vec4(1.0, 1.0, 1.0, glowing);
    vTip = vec2(0.0);
    vCell = vec2(0.0);
}
