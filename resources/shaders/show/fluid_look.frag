#version 330 core
// What the ink looks like: ink on paper, smoke, thick paint, oil on water.
#include <show_common.glsl>
uniform sampler2D inkTex;
uniform vec4 look;                      // 0 ink, 1 smoke, 2 paint, 3 oil; width over height; 1: no ground; strength
uniform vec4 paper;                     // color; 1: endless
in vec2 uv;
out vec4 fragColor;

float bodyAt(vec2 at) { return textureLod(inkTex, at, 0.0).a; }
vec2 away(vec2 way) { return vec2(way.x / look.y, way.y); }

void main() {
    vec4 ink = textureLod(inkTex, uv, 0.0);
    float body = ink.a * look.w;
    vec3 tone = clamp(ink.rgb / max(ink.a, 1e-3), 0.0, 1.0), color, ground = paper.rgb;
    // Slope of the ink, over a distance that does not depend on its fineness.
    const float reach = 0.0035;
    vec2 slope = vec2(bodyAt(uv + away(vec2(reach, 0.0))) - bodyAt(uv - away(vec2(reach, 0.0))), bodyAt(uv + vec2(0.0, reach)) - bodyAt(uv - vec2(0.0, reach))) * look.w;
    vec2 onPaper = uv * vec2(look.y, 1.0);
    float cover;
    if (look.x < 0.5) {
        // Light goes through the ink and comes back: the more ink, the deeper its color. It gathers along the edges and in the fibres.
        float fibre = softNoise(vec3(onPaper * vec2(420.0, 140.0), 1.0)) * 0.5 + softNoise(vec3(onPaper * vec2(130.0, 380.0), 4.0)) * 0.5;
        float deep = body * (0.82 + 0.36 * fibre) + min(length(slope), 1.0) * 0.7;
        vec3 through = pow(clamp(tone * 0.94 + 0.02, 0.0, 1.0), vec3(1.5 * deep));
        float grain = 0.965 + 0.05 * fibre;
        cover = 1.0 - min(through.r, min(through.g, through.b));
        color = look.z > 0.5 ? (through - 1.0 + cover) / max(cover, 1e-3) : ground * grain * through;
    } else if (look.x < 1.5) {
        // The light comes from above: what is under a thick part stays in its shadow. Smoke is light: a dark ink gives a clear one.
        vec3 clear = tone / max(max(tone.r, max(tone.g, tone.b)), 0.2);
        float over = 0.0;
        for (int i = 1; i <= 8; ++i) over += bodyAt(uv + away(vec2(-0.35, -1.0) * 0.011 * float(i))) * look.w;
        float lit = exp(-over * 0.22);
        cover = 1.0 - exp(-3.2 * body);
        color = mix(clear, vec3(luma(clear)), 0.12 * lit) * (0.42 + 0.83 * lit) + 0.14 * lit * cover;
        if (look.z < 0.5) color *= cover;
    } else if (look.x < 2.5) {
        // Thick paint: its relief catches the light, and shades the canvas beside it.
        vec3 n = normalize(vec3(-slope * 2.6, 1.0)), to = normalize(vec3(-0.45, -0.65, 0.62));
        float day = max(dot(n, to), 0.0), shine = pow(max(dot(reflect(-to, n), vec3(0.0, 0.0, 1.0)), 0.0), 40.0);
        cover = smoothstep(0.05, 0.16, body);
        float weave = 0.93 + 0.07 * sin(onPaper.x * 900.0) * sin(onPaper.y * 900.0), beside = smoothstep(0.05, 0.6, bodyAt(uv + away(vec2(-0.006, -0.009))) * look.w);
        vec3 wet = tone * (0.30 + 1.08 * day) + shine * 0.5;
        color = look.z > 0.5 ? wet : mix(ground * weave * (1.0 - 0.45 * beside), wet, cover);
    } else {
        // A film of oil sends back some colors and not others, by its thickness: the bands follow one another where it thins out.
        vec3 clear = tone / max(max(tone.r, max(tone.g, tone.b)), 0.2);
        float thick = log(1.0 + 14.0 * body) * 0.75 + 0.18 * softNoise(vec3(onPaper * 4.0, 2.0));
        vec3 bands = 0.5 + 0.5 * cos(2.0 * PI * (thick * vec3(1.0, 1.19, 1.43) + vec3(0.0, 0.08, 0.2)));
        vec3 n = normalize(vec3(-slope * 1.4, 1.0));
        float sky = 0.45 + 0.55 * smoothstep(-0.4, 0.9, dot(n, normalize(vec3(-0.5, -0.7, 0.5))));
        float shine = pow(max(dot(n, normalize(vec3(-0.35, -0.5, 1.4))), 0.0), 60.0);
        cover = 1.0 - exp(-9.0 * body);
        color = mix(vec3(luma(bands)), bands, 0.85) * mix(vec3(0.7), clear * 1.25, 0.55) * sky * 1.3 + shine * 0.1 * clear;
        if (look.z < 0.5) color = mix(clear * 0.03, color, cover);
    }
    fragColor = vec4(clamp(color, 0.0, 1.0), look.z > 0.5 ? cover : 1.0);
}
