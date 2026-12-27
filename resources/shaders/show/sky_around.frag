#version 330 core
// The surroundings behind everything, more or less out of focus.
#include <show_common.glsl>
#include <scene.glsl>
uniform float blur;
uniform float strength;
in vec2 oUv0;
out vec4 fragColor;
void main() {
    vec4 far = uInvViewProj * vec4(gl_FragCoord.xy * uScreen.zw * 2.0 - 1.0, 1.0, 1.0);
    vec3 d = normalize(far.xyz / far.w - uEye.xyz);
    fragColor = vec4(toScreen(around(d, blur) * strength), 1.0);
}
