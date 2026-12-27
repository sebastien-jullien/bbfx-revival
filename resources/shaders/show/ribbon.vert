#version 330 core
// A ribbon always shows its width to the camera.
#include <show_common.glsl>
#include <scene.glsl>
in vec4 vertex;                         // place, edge: -1 or 1, 0 where the ribbon is cut
in vec4 uv0;                            // direction, ribbon number + age from 0 (head) to 1 (tail)
uniform mat4 viewProj;
uniform vec3 eye;
uniform vec4 ribbon;                    // width, taper, sound, how many
out float vSeen;
out vec3 vAlong;                        // age, edge, chance of this ribbon
void main() {
    float which = floor(uv0.w), age = uv0.w - which;
    vec3 way = dot(uv0.xyz, uv0.xyz) > 1e-10 ? normalize(uv0.xyz) : vec3(1.0, 0.0, 0.0);
    vec3 side = cross(way, eye - vertex.xyz);
    side = dot(side, side) > 1e-8 ? normalize(side) : vec3(0.0, 1.0, 0.0);
    float width = ribbon.x * 0.5 * (1.0 + ribbon.z * soundBand(which / max(ribbon.w, 1.0)));
    width *= mix(1.0, (1.0 - age) * smoothstep(0.0, 0.04, age + 0.01), ribbon.y);
    gl_Position = viewProj * vec4(vertex.xyz + side * vertex.w * width, 1.0);
    vSeen = seenThrough(vertex.xyz);
    vAlong = vec3(age, vertex.w, hash11(which * 1.7 + 0.3));
}
