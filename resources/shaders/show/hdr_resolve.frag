#version 330 core
// From the drawn objects to linear light, with contact shade and haze.
#include <show_common.glsl>
uniform sampler2D sceneTex;
uniform sampler2D shadeTex;
uniform sampler2D hazeTex;
uniform float shade;        // 0: none
uniform float hazy;         // 0 or 1
in vec2 uv;
out vec4 fragColor;
void main() {
    vec3 color = min(toLinear(textureLod(sceneTex, uv, 0.0).rgb), vec3(400.0));
    if (any(isnan(color)) || any(isinf(color))) color = vec3(0.0);
    if (shade > 0.0) {
        float seen = mix(1.0, textureLod(shadeTex, uv, 0.0).r, min(shade, 1.0));
        if (shade > 1.0) seen = mix(seen, seen * seen, shade - 1.0);
        color *= mix(seen, 1.0, clamp(luma(color) * 0.25, 0.0, 1.0));      // light sources keep their light
    }
    if (hazy > 0.0) {
        vec4 haze = textureLod(hazeTex, uv, 0.0);
        color = color * haze.a + haze.rgb;
    }
    fragColor = vec4(color, 1.0);
}
