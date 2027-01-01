#version 330 core
// A burning lens: nearly white in its heart, its colour at the rim. Around it, the dazzle, with its fine rays.
#include <show_common.glsl>
#include <scene.glsl>
uniform sampler2D depthTex;
uniform vec4 drawn;
uniform int dazzle;
in vec2 vCorner;
flat in vec4 vColor;
flat in vec4 vPlace;
out vec4 fragColor;
void main() {
    float r = length(vCorner);
    if (dazzle > 0) {
        if (r >= 1.0) discard;
        float a = atan(vCorner.y, vCorner.x), far = r * vColor.w, soft = (1.0 - r * r) * (1.0 - r * r);
        float rays = 0.7;
        if (dazzle == 1) rays = 0.45 + 0.9 * pow(abs(cos(a * 3.0 + 0.4)), 60.0 * min(1.0, r * 4.0) + 2.0) + 0.5 * pow(abs(cos(a * 5.0 + 1.1)), 90.0 * min(1.0, r * 4.0) + 2.0);
        fragColor = vec4(min(vColor.rgb * (soft * rays / (far * far + vPlace.w * vPlace.w)), vec3(60.0)), 0.0);
        return;
    }
    vec2 at = gl_FragCoord.xy * drawn.zw;
    float depth = textureLod(depthTex, at, 0.0).r;
    if (depth < 1.0) {
        vec4 p = uInvViewProj * vec4(at * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
        if (length(p.xyz / p.w - uEye.xyz) < vPlace.x - vPlace.y - 0.004 * vPlace.x) discard;
    }
    float inside = clamp((1.0 - r) / max(vColor.w, 1e-3) + 0.5, 0.0, 1.0);
    if (inside <= 0.0) discard;
    // A ring of glass around the chip, seen only from close by.
    float heart = 1.0 - smoothstep(0.15, 0.62, r), glass = 0.55 + 0.45 * smoothstep(0.62, 0.86, r) - 0.25 * smoothstep(0.9, 1.0, r);
    vec3 light = vColor.rgb * mix(glass + 1.4 * heart, 1.0, vPlace.w);
    fragColor = vec4(min(mix(light, vec3(luma(light)), 0.6 * mix(heart, 0.4, vPlace.w)) , vec3(300.0)) * inside, 0.0);
}
