#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <swarm.glsl>
uniform mat4 worldViewProj;
invariant gl_Position;           // the depth pass and the matter pass meet on the same points
uniform mat4 world;
out vec3 vPlace;
out vec3 vOwn;
out vec3 vNormal;
out vec2 vUv;
out vec4 vTint;
out vec2 vTip;
flat out vec2 vCell;
void main() {
    vec3 at, n;
    placeCopy(at, n, vOwn, vTint);
    vOwn *= length(world[0].xyz);           // matters keep their grain whatever the size
    gl_Position = worldViewProj * vec4(at, 1.0);
    vPlace = (world * vec4(at, 1.0)).xyz;
    vNormal = transpose(inverse(mat3(world))) * n;
    vUv = uv0;
    vTip = tip;
    vCell = uv5.xy;
}
