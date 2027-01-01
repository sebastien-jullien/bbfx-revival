#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
uniform sampler2D depthTex;
uniform vec4 drawn;
flat in int vLamp;
in vec2 vAt;
flat in vec4 vShape;
out vec4 fragColor;
void main() {
    vec4 path = fieldAt(vLamp + 1), third = fieldAt(vLamp + 4), tiles = fieldAt(vLamp + 6), rest = fieldAt(vLamp + 7);
    vec2 at = gl_FragCoord.xy * drawn.zw;
    float depth = textureLod(depthTex, at, 0.0).r;
    if (depth < 1.0) {
        vec4 p = uInvViewProj * vec4(at * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0), place = fieldAt(vLamp);
        float far = length(place.xyz + path.xyz * clamp(vAt.x, 0.0, path.w) - uEye.xyz);        // here, not between its two ends: its middle is nearer
        if (length(p.xyz / p.w - uEye.xyz) < far - third.y * 1.5 - 0.4 - 0.004 * far) discard;
    }
    // Round ends.
    float past = max(max(-vAt.x, vAt.x - path.w), 0.0) / vShape.z, r = length(vec2(past, vAt.y));
    float inside = clamp((1.0 - r) / vShape.y + 0.5, 0.0, 1.0);
    if (inside <= 0.0) discard;
    float cells = third.w, place = clamp(vAt.x / path.w, 0.0, 0.9999) * cells;
    vec3 sharp = fieldAt(int(rest.w) + int(place)).rgb, light = mix(tubePicture(tiles, rest, cells, place - 0.5, 1.0).rgb * forceOf(rest), sharp, 0.65);
    // The pixels, just told apart through the milky glass.
    float joint = 1.0 - 0.3 * smoothstep(0.3, 0.5, abs(fract(place) - 0.5)) * smoothstep(3.0, 9.0, vShape.w);
    float round_ = 0.55 + 0.45 * sqrt(max(1.0 - vAt.y * vAt.y, 0.0));
    light *= 3.2 * joint * round_ * vShape.x;
    fragColor = vec4(min(mix(light, vec3(luma(light)), 0.22 * round_), vec3(200.0)) * inside, 0.0);
}
