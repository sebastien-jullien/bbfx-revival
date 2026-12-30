#version 330 core
// What a surface of this roughness reflects: many directions, more of them near the mirror one.
#include <show_common.glsl>
#include <cube_face.glsl>
uniform samplerCube cubeTex;
uniform float rough;
uniform float side;
in vec2 uv;
out vec4 fragColor;
float reversed(uint b) {
    b = (b << 16u) | (b >> 16u);
    b = ((b & 0x55555555u) << 1u) | ((b & 0xAAAAAAAAu) >> 1u);
    b = ((b & 0x33333333u) << 2u) | ((b & 0xCCCCCCCCu) >> 2u);
    b = ((b & 0x0F0F0F0Fu) << 4u) | ((b & 0xF0F0F0F0u) >> 4u);
    b = ((b & 0x00FF00FFu) << 8u) | ((b & 0xFF00FF00u) >> 8u);
    return float(b) * 2.3283064365386963e-10;
}
void main() {
    vec3 n = faceDirection(uv);
    if (rough == 0.0) { fragColor = vec4(textureLod(cubeTex, n, 0.0).rgb, 1.0); return; }
    vec3 t = normalize(cross(abs(n.y) < 0.99 ? vec3(0, 1, 0) : vec3(1, 0, 0), n)), b = cross(n, t);
    float a = rough * rough, total = 0.0;
    vec3 sum = vec3(0.0);
    const uint COUNT = 256u;
    for (uint i = 0u; i < COUNT; ++i) {
        float x = (float(i) + 0.5) / float(COUNT), y = reversed(i), cosine = sqrt((1.0 - y) / (1.0 + (a * a - 1.0) * y));
        float sine = sqrt(1.0 - cosine * cosine), turn = 2.0 * PI * x;
        vec3 h = t * cos(turn) * sine + b * sin(turn) * sine + n * cosine, l = 2.0 * dot(n, h) * h - n;
        float nl = dot(n, l);
        if (nl <= 0.0) continue;
        float spread = cosine * cosine * (a * a - 1.0) + 1.0, d = a * a / (PI * spread * spread) * 0.25;
        float level = max(0.5 * log2(side * side * 6.0 / (4.0 * PI * float(COUNT) * d + 1e-4)) + 0.5, 0.0);
        sum += min(textureLod(cubeTex, l, level).rgb, vec3(80.0)) * nl;
        total += nl;
    }
    fragColor = vec4(sum / max(total, 1e-4), 1.0);
}
