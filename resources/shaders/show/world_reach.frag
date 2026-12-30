#version 330 core
// How far one can go in a world without touching anything, for sixteen points of the picture at a time: a cone, not a line.
#include <show_common.glsl>
#include <scene.glsl>
#include <solids.glsl>
#include <world.glsl>
uniform mat4 inverseViewProj;
uniform vec4 cone;                      // width of a unit of clip space across and up, spread of a cone, steps
out vec4 fragColor;
void main() {
    vec2 at = gl_FragCoord.xy * cone.xy - 1.0;
    vec4 a = inverseViewProj * vec4(at, -1.0, 1.0), b = inverseViewProj * vec4(at, 1.0, 1.0);
    vec3 from = (intoWorld * vec4(a.xyz / a.w, 1.0)).xyz, way = normalize(mat3(intoWorld) * (b.xyz * a.w - a.xyz * b.w) * sign(a.w));
    float t = 0.0;
    fragColor = vec4(walk(from, way, int(cone.w), cone.z, t) ? max(t, 0.0) : t);
}
