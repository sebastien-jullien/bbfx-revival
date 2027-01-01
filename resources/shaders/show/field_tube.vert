#version 330 core
// The room where a tube's glow shows. Only the far side is drawn.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
uniform int firstLamp;
// Read once here for every point of the glow.
flat out vec4 vPlace, vPath, vThird, vFacing, vTiles, vRest;
flat out float vForce;
void main() {
    int lamp = lampAt(firstLamp + gl_VertexID / 36), v = gl_VertexID % 36;
    vec4 place = fieldAt(lamp), path = fieldAt(lamp + 1), third = fieldAt(lamp + 4);
    vPlace = place;
    vPath = path;
    vThird = third;
    vFacing = fieldAt(lamp + 3);
    vTiles = fieldAt(lamp + 6);
    vRest = fieldAt(lamp + 7);
    vForce = forceOf(vRest);
    vec3 side = normalize(abs(path.y) > 0.9 ? cross(path.xyz, vec3(1, 0, 0)) : cross(path.xyz, vec3(0, 1, 0))), high = cross(side, path.xyz);
    const vec3 kBox[8] = vec3[8](vec3(-1, -1, 0), vec3(1, -1, 0), vec3(1, 1, 0), vec3(-1, 1, 0), vec3(-1, -1, 1), vec3(1, -1, 1), vec3(1, 1, 1), vec3(-1, 1, 1));
    const int kSides[36] = int[36](0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7);
    vec3 corner = kBox[kSides[v]];
    float glow = min(third.z * 0.25, 40.0);
    gl_Position = uViewProj * vec4(place.xyz + path.xyz * mix(-glow, path.w + glow, corner.z) + (side * corner.x + high * corner.y) * glow, 1.0);
    gl_Position.z = 0.0;
    if (third.x <= 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
}
