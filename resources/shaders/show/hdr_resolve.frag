#version 330 core
// From the drawn objects to linear light, with contact shade and haze.
#include <show_common.glsl>
uniform sampler2D sceneTex;
uniform sampler2D shadeTex;
uniform sampler2D hazeTex;
uniform sampler2D depthTex;
uniform float shade;        // 0: none
uniform float hazy;         // 0 or 1
in vec2 uv;
out vec4 fragColor;

// The haze is half size and dithered: its nine neighbours melt the pattern, but only those on the same surface.
vec4 airAt(vec2 at) {
    vec2 unit = 1.0 / vec2(textureSize(hazeTex, 0));
    float here = 1.00001 - textureLod(depthTex, at, 0.0).r, all = 0.0;
    vec4 sum = vec4(0.0);
    for (int i = 0; i < 9; ++i) {
        vec2 place = at + unit * vec2(float(i % 3) - 1.0, float(i / 3) - 1.0);
        float there = 1.00001 - textureLod(depthTex, place, 0.0).r;
        float near = 1.0 - smoothstep(0.05, 0.3, abs(there - here) / max(there, here));
        sum += textureLod(hazeTex, place, 0.0) * near;
        all += near;
    }
    return sum / all;      // the middle one always counts
}

void main() {
    vec3 color = min(toLinear(textureLod(sceneTex, uv, 0.0).rgb), vec3(400.0));
    if (any(isnan(color)) || any(isinf(color))) color = vec3(0.0);
    if (shade > 0.0) {
        float seen = mix(1.0, textureLod(shadeTex, uv, 0.0).r, min(shade, 1.0));
        if (shade > 1.0) seen = mix(seen, seen * seen, shade - 1.0);
        color *= mix(seen, 1.0, clamp(luma(color) * 0.25, 0.0, 1.0));      // light sources keep their light
    }
    if (hazy > 0.0) {
        vec4 haze = airAt(uv);
        color = color * haze.a + haze.rgb;
    }
    fragColor = vec4(color, 1.0);
}
