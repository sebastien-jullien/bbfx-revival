#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <solids.glsl>
#include <sculpt.glsl>
in vec4 vClip;
void main() {
    vec3 from, way;
    float enter, leave, t, trap;
    if (!pathInBox(vClip, from, way, enter, leave)) discard;
    if (!walk(from, way, enter, leave, int(sculptMore.x * 0.6), 0.0015, t, trap)) discard;
    vec4 p = viewProj * (world * vec4(from + way * t, 1.0));
    gl_FragDepth = clamp(p.z / p.w * 0.5 + 0.5, 0.0, 1.0);
}
