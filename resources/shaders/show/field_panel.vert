#version 330 core
// The room a panel lights: its face, carried away and widened. Only the far side is drawn.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
uniform int firstLamp;
uniform float nearOnly;                 // 1: only where each small beam still shows
flat out int vLamp;
void main() {
    int lamp = lampAt(firstLamp + gl_VertexID / 36), v = gl_VertexID % 36;
    vLamp = lamp;
    vec4 place = fieldAt(lamp), path = fieldAt(lamp + 1), third = fieldAt(lamp + 2), more = fieldAt(lamp + 3), right = fieldAt(lamp + 4), down = fieldAt(lamp + 5);
    float across = 1.0 / length(right.xyz), high = 1.0 / length(down.xyz);
    float reach = third.w * 0.96;
    if (nearOnly > 0.5) reach = min(reach, max(1.02 - third.y, 0.0) / max(third.z, 1e-5));
    const vec3 kBox[8] = vec3[8](vec3(-1, -1, 0), vec3(1, -1, 0), vec3(1, 1, 0), vec3(-1, 1, 0), vec3(-1, -1, 1), vec3(1, -1, 1), vec3(1, 1, 1), vec3(-1, 1, 1));
    const int kSides[36] = int[36](0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7);
    vec3 corner = kBox[kSides[v]];
    if (dot(cross(down.xyz, right.xyz), path.xyz) < 0.0) corner.x = -corner.x;          // a picture shown the other way round: the far side stays the far side
    float cell = sqrt(across * high), wide = (third.y + third.z * reach * corner.z) * cell;
    vec2 half_ = vec2(more.y - 1.0, more.z - 1.0) * 0.5 * vec2(across, high) + wide;
    vec3 p = place.xyz + path.xyz * (more.x + reach * corner.z) + right.xyz * across * corner.x * half_.x + down.xyz * high * corner.y * half_.y;
    gl_Position = uViewProj * vec4(p, 1.0);
    gl_Position.z = 0.0;
    if (third.x <= 0.0 || reach <= 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
}
