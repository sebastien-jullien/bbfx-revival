#version 330 core
// Halves the image with 13 taps. The first pass keeps only the brightest light, and measures the
// image: the average of alpha is the logarithm of its brightness.
#include <show_common.glsl>
uniform sampler2D colorTex;
uniform sampler2D exposureTex;
uniform float first;
uniform float exposure;
uniform float threshold;
uniform float hard;                     // 1: nothing at all below the threshold
in vec2 uv;
out vec4 fragColor;

vec4 tap(vec2 offset, vec2 texel) {
    vec4 c = texture(colorTex, uv + offset * texel);
    if (first > 0.0) c.a = log2(max(luma(c.rgb), 1e-4));
    return c;
}
vec4 box(vec4 a, vec4 b, vec4 c, vec4 d) {
    if (first == 0.0) return (a + b + c + d) * 0.25;
    // A lone burning pixel must not flicker: its weight falls with its brightness.
    vec4 w = 1.0 / (1.0 + vec4(luma(a.rgb), luma(b.rgb), luma(c.rgb), luma(d.rgb)));
    vec3 rgb = (a.rgb * w.x + b.rgb * w.y + c.rgb * w.z + d.rgb * w.w) / (w.x + w.y + w.z + w.w);
    return vec4(rgb, (a.a + b.a + c.a + d.a) * 0.25);
}

void main() {
    vec2 t = 1.0 / vec2(textureSize(colorTex, 0));
    vec4 a = tap(vec2(-2, -2), t), b = tap(vec2(0, -2), t), c = tap(vec2(2, -2), t);
    vec4 d = tap(vec2(-1, -1), t), e = tap(vec2(1, -1), t);
    vec4 f = tap(vec2(-2, 0), t), g = tap(vec2(0, 0), t), h = tap(vec2(2, 0), t);
    vec4 i = tap(vec2(-1, 1), t), j = tap(vec2(1, 1), t);
    vec4 k = tap(vec2(-2, 2), t), l = tap(vec2(0, 2), t), m = tap(vec2(2, 2), t);
    vec4 color = box(d, e, i, j) * 0.5 + (box(a, b, f, g) + box(b, c, g, h) + box(f, g, k, l) + box(g, h, l, m)) * 0.125;
    if (first > 0.0) {
        color.rgb *= exposure * textureLod(exposureTex, vec2(0.5), 0.0).r;
        float peak = max(color.r, max(color.g, color.b)), knee = threshold * 0.5 * (1.0 - hard) + 1e-4;
        float soft = clamp(peak - threshold + knee, 0.0, 2.0 * knee);
        color.rgb *= max(soft * soft / (4.0 * knee), peak - threshold) / max(peak, 1e-4);
    }
    fragColor = color;
}
