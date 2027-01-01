#version 330 core
// A truss. Its tubes are often thinner than a point of the picture: drawn as they are, they come out in dashes.
// They never get thinner than a point, and what they gain in width they lose in strength (pbr.frag, THIN).
#include <show_common.glsl>
#include <scene.glsl>
in vec4 vertex;
in vec3 normal;
in vec2 uv0;
in vec4 uv1;                            // the middle of its tube, w: its radius; 0: a plate, left as it is
uniform mat4 worldViewProj;
uniform mat4 world;
out vec3 vPlace;
out vec3 vOwn;
out vec3 vNormal;
out vec2 vUv;
out vec2 vThin;                         // part of the point that is really covered; 1 where the tube is wide enough to look round
void main() {
    vec4 place = vertex;
    vThin = vec2(1.0);
    float deep = (worldViewProj * vertex).w;
    if (uv1.w > 0.0 && deep > 0.0) {
        // A little over half a point, in the lengths of the model.
        float least = 1.3 * deep / (length(vec3(worldViewProj[0][1], worldViewProj[1][1], worldViewProj[2][1])) * uScreen.y);
        vThin = vec2(min(uv1.w / least, 1.0), smoothstep(1.0, 4.0, uv1.w / least));
        place.xyz = uv1.xyz + (vertex.xyz - uv1.xyz) / vThin.x;
    }
    gl_Position = worldViewProj * place;
    vPlace = (world * place).xyz;
    vOwn = place.xyz * vec3(length(world[0].xyz), length(world[1].xyz), length(world[2].xyz));
    vNormal = mat3(world) * normal;
    vUv = uv0;
}
