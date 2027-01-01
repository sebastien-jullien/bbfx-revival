#version 330 core
// From light to screen: glow, exposure, film curve, colours.
#include <show_common.glsl>
uniform sampler2D colorTex;
uniform sampler2D bloomTex;
uniform sampler2D exposureTex;
uniform sampler3D tableTex;
uniform float exposure, bloom, aberration, vignette, aspect;
uniform float temperature, tint, contrast, saturation;
uniform vec3 shadows, mids, lights;
uniform float moodContrast, moodSaturation, fade;
uniform float tableAmount;
uniform vec3 tableLow, tableHigh;       // colors at both ends of the table
uniform float exact;                    // 1: colours exactly as painted, without exposure, film curve, mood nor vignette
in vec2 uv;
out vec4 fragColor;

// Straight in the middle, a gentle toe in the dark, a long shoulder in the light (H. Uchimura).
vec3 film(vec3 x) {
    const float m = 0.22, a = 1.0, c = 1.28, s0 = 0.532, c2 = 1.0 / (1.0 - s0);
    vec3 toe = m * pow(max(x, vec3(0.0)) / m, vec3(c));
    vec3 straight = m + a * (x - m);
    vec3 shoulder = 1.0 - (1.0 - s0) * exp(-c2 * (x - s0));
    vec3 w0 = 1.0 - smoothstep(vec3(0.0), vec3(m), x), w2 = step(vec3(s0), x);
    return toe * w0 + straight * (1.0 - w0 - w2) + shoulder * w2;
}

void main() {
    vec2 c = uv - 0.5;
    vec3 color;
    if (aberration > 0.0) {
        vec2 shift = c * dot(c, c) * aberration * 0.05;
        color = vec3(textureLod(colorTex, uv - shift, 0.0).r, textureLod(colorTex, uv, 0.0).g, textureLod(colorTex, uv + shift, 0.0).b);
    } else color = textureLod(colorTex, uv, 0.0).rgb;
    vec3 painted = color + (bloom > 0.0 ? textureLod(bloomTex, uv, 0.0).rgb * bloom : vec3(0.0));
    color *= exposure * textureLod(exposureTex, vec2(0.5), 0.0).r;
    if (bloom > 0.0) color += textureLod(bloomTex, uv, 0.0).rgb * bloom;
    vec2 v = c * vec2(aspect / 1.6, 1.0);
    float dim = 1.0 + 2.2 * dot(v, v);
    color *= mix(1.0, 1.0 / (dim * dim), vignette);
    color *= vec3(1.0 + 0.28 * temperature + 0.08 * tint, 1.0 - 0.14 * tint, 1.0 - 0.28 * temperature + 0.08 * tint);

    // Very strong colours turn white, as on film, instead of sticking to one primary.
    float peak = max(color.r, max(color.g, color.b));
    color = mix(color, vec3(luma(color) * 0.6 + peak * 0.4), 0.55 * smoothstep(1.5, 22.0, peak));
    color = toScreen(film(color));

    color = color * mix(vec3(1.0), lights, color) + shadows * (1.0 - color) * (1.0 - color);
    color = pow(max(color, vec3(0.0)), 1.0 / mids);
    color = (color - 0.42) * contrast * moodContrast + 0.42;
    color = max(mix(vec3(luma(color)), color, saturation * moodSaturation), vec3(0.0));
    color = color * (1.0 - fade) + fade;
    if (tableAmount > 0.0) {
        float size = float(textureSize(tableTex, 0).x);
        color = mix(color, texture(tableTex, clamp((color - tableLow) / (tableHigh - tableLow), 0.0, 1.0) * (size - 1.0) / size + 0.5 / size).rgb, tableAmount);
    }
    fragColor = vec4(mix(color, toScreen(min(painted, vec3(1.0))), exact), 1.0);
}
