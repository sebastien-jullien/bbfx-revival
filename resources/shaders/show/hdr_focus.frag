#version 330 core
// Depth of field in a single gather, from the centre outwards (D. Gustafsson). Half size.
uniform sampler2D readyTex;     // hdr_focus_ready.frag
uniform float spread;           // half points per step of blur: 1 up to 1080 lines
in vec2 uv;
out vec4 fragColor;

void main() {
    vec2 texel = 1.0 / vec2(textureSize(readyTex, 0));
    vec4 here = textureLod(readyTex, uv, 0.0);
    float size = abs(here.a), total = 1.0, radius = 1.0;
    vec3 color = here.rgb;
    for (float angle = 0.0; radius < 14.0; angle += 2.39996323) {
        vec4 there = textureLod(readyTex, uv + vec2(cos(angle), sin(angle)) * texel * radius * spread, 0.0);
        float wide = there.a > here.a ? min(abs(there.a), size * 2.0) : abs(there.a);     // what is behind does not spill over
        color += mix(color / total, there.rgb, smoothstep(radius - 0.5, radius + 0.5, wide));
        total += 1.0;
        radius += 1.0 / radius;
    }
    fragColor = vec4(color / total, smoothstep(0.4, 1.4, size));
}
