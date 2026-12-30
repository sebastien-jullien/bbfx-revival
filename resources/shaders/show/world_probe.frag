#version 330 core
// Two points of the way: how far the next wall is ahead, and the nearest one around. The place of the world, then the eye.
#include <show_common.glsl>
#include <scene.glsl>
#include <solids.glsl>
#include <world.glsl>
uniform vec4 eyePlace;                  // in the world
out vec4 fragColor;
void main() {
    vec3 at = gl_FragCoord.x < 1.0 ? vec3(wayAt(0.0), 0.0) : eyePlace.xyz;
    coloured = false;
    float near = worldAt(at) / worldMore.w, t = 0.0;
    // Ahead: along the way for as long as it stays free, as a traveller looks, then straight on.
    vec3 way = normalize(vec3(wayAt(at.z + 3.0) - wayAt(at.z), 3.0));
    walk(at, way, 160, 0.002, t);
    fragColor = vec4(min(t, worldMore.x), near, 0.0, 1.0);
}
