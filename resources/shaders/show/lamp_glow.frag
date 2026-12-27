#version 330 core
// The lamp itself: a small bright disc in a halo.
#include <show_common.glsl>
uniform float strength;
in vec4 vColor;
in vec2 vUv;
out vec4 fragColor;
void main() {
    float r = length(vUv * 2.0 - 1.0);
    float disc = 1.0 - smoothstep(0.32, 0.42, r), halo = pow(max(1.0 - r, 0.0), 3.0);
    vec3 light = toLinear(vColor.rgb) * strength;
    fragColor = vec4(toScreen(mix(light, vec3(luma(light)), 0.5 * disc) * (disc + 0.35 * halo)), 1.0);
}
