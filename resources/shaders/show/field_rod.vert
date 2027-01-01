#version 330 core
// The glowing tubes themselves: a milky band that always faces us.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
uniform int firstLamp;
uniform float floorAt;
flat out int vLamp;
out vec2 vAt;                           // along, across (1: the edge)
flat out vec4 vShape;                   // faint, 1 / width in pixels, radius drawn, pixels in a cell
void main() {
    const vec2 kCorners[6] = vec2[6](vec2(0, -1), vec2(1, -1), vec2(1, 1), vec2(0, -1), vec2(1, 1), vec2(0, 1));
    int lamp = lampAt(firstLamp + gl_VertexID / 6);
    vec2 corner = kCorners[gl_VertexID % 6];
    vLamp = lamp;
    vec4 place = fieldAt(lamp), path = fieldAt(lamp + 1), third = fieldAt(lamp + 4), facing = fieldAt(lamp + 3);
    vec3 middle = place.xyz + path.xyz * path.w * 0.5, away = uEye.xyz - middle, end = place.xyz + path.xyz * path.w * corner.x;
    float far = max(length(uEye.xyz - end), 1e-3), pixel = uFieldMore.z * far, wide = max(third.y, 0.7 * pixel);
    vec3 side = normalize(cross(path.xyz, uEye.xyz - end) + vec3(1e-6, 0.0, 0.0));
    vec3 p = end + path.xyz * (corner.x * 2.0 - 1.0) * wide + side * corner.y * (wide + pixel);
    vAt = vec2(corner.x * path.w + (corner.x * 2.0 - 1.0) * wide, corner.y * (wide + pixel) / wide);
    vShape = vec4(third.y / wide, pixel / wide, wide, path.w / third.w / pixel);
    gl_Position = uViewProj * vec4(p, 1.0);
    gl_Position.z = 0.0;
    if (facing.w > 0.5) vShape.x *= smoothstep(-0.12, 0.2, dot(facing.xyz, normalize(away)));
    if (third.w <= 0.0 || middle.y < floorAt) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
}
