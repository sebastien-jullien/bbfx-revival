#version 330 core
// Every gobo, drawn once: a 256 tile each, then four smaller and softer sizes.
#include <show_common.glsl>
in vec2 uv;
out vec4 fragColor;

float disc(vec2 p, float r) { return 1.0 - smoothstep(r - 0.004, r + 0.004, length(p)); }
float above(float x) { return smoothstep(-0.004, 0.004, x); }
mat2 spun(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }
// Distances to the two nearest seeds, and a number for the nearest.
vec4 seeds(vec2 p, float loose) {
    vec2 i = floor(p), f = fract(p);
    float a = 9.0, b = 9.0;
    vec2 who = vec2(0.0);
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) {
        vec2 c = vec2(float(x), float(y));
        vec3 h = hash33(vec3(i + c, 7.0));
        vec2 d = c + 0.5 + (h.xy - 0.5) * loose - f;
        float far = length(d);
        if (far < a) { b = a; a = far; who = h.yz; } else b = min(b, far);
    }
    return vec4(a, b, who);
}
float starShape(vec2 p, float points, float r, float deep) {
    float a = atan(p.x, -p.y), part = 2.0 * PI / points;
    a = abs(mod(a + part * 0.5, part) - part * 0.5);
    vec2 q = vec2(cos(a), sin(a)) * length(p), tip = vec2(r, 0.0), hollow = vec2(cos(part * 0.5), sin(part * 0.5)) * r * deep, edge = hollow - tip;
    return (edge.x * (q.y - tip.y) - edge.y * (q.x - tip.x)) / length(edge);       // above 0: inside
}

vec3 gobo(int which, vec2 q) {
    float r = length(q), a = atan(q.y, q.x);
    if (which == 1) {                                                       // dots, on rings
        float sum = disc(q, 0.13);
        for (int ring = 1; ring <= 2; ++ring) {
            float n = float(ring) * 6.0, at = floor(a / (2.0 * PI) * n + 0.5) / n * 2.0 * PI;
            sum += disc(q - vec2(cos(at), sin(at)) * 0.36 * float(ring), 0.13);
        }
        return vec3(sum);
    }
    if (which == 2) return vec3(above(0.27 - abs(fract(q.x * 2.5 + 0.5) - 0.5)));                             // bars
    if (which == 3) { vec2 c = abs(fract(q * 3.0) - 0.5); return vec3(above(0.36 - max(c.x, c.y))); }          // grid
    if (which == 4) {                                                       // foliage: leaves over leaves
        float open = 1.0;
        for (int i = 0; i < 26; ++i) {
            vec3 h = hash31(float(i) * 7.31 + 2.0);
            vec2 p = spun(h.z * 6.283) * (q - (h.xy * 2.2 - 1.1));
            float size = 0.2 + 0.16 * fract(h.z * 17.0), along = p.x / size;
            float half_ = 0.42 * size * (1.0 - along * along) * (1.0 - 0.3 * along);
            open *= 1.0 - step(abs(along), 1.0) * above(half_ - abs(p.y)) * smoothstep(0.0, 0.012, abs(p.y));
        }
        return vec3(open);
    }
    if (which == 5) {                                                       // branches
        vec2 p = q + 0.14 * vec2(softNoise(vec3(q * 4.0, 1.0)), softNoise(vec3(q * 4.0, 8.0)));
        float thin = 1.0;
        for (int i = 0; i < 4; ++i) {
            float scale = 1.3 * pow(1.75, float(i)), ridge = abs(softNoise(vec3(p * scale * 1.6, 3.0 + float(i) * 5.0)) - 0.5);
            thin *= smoothstep(0.0, 0.012, ridge - 0.035 / (1.0 + float(i) * 0.55));
        }
        return vec3(thin);
    }
    if (which == 6) {                                                       // stained glass
        vec4 s = seeds(q * 2.6 + 4.3, 0.85);
        vec3 tone = 0.5 + 0.5 * cos(6.283 * (s.z + vec3(0.0, 0.35, 0.62)));
        return mix(vec3(1.0), tone * tone * 1.3, 0.92) * above(s.y - s.x - 0.07) * (0.75 + 0.35 * softNoise(vec3(q * 18.0, 2.0)));
    }
    if (which == 7) { vec4 s = seeds(q * 3.4 + 9.1, 1.0); return vec3(above(s.y - s.x - 0.12) * step(0.42, s.z)); }   // shards
    if (which == 8) return vec3(above(starShape(q, 5.0, 0.86, 0.40)));                                         // star
    if (which == 9) {                                                       // stars, scattered
        float sum = 0.0;
        for (int i = 0; i < 16; ++i) {
            float turn = float(i) * 2.39996, far = 0.93 * sqrt((float(i) + 0.4) / 16.0);
            sum = max(sum, above(starShape(spun(turn * 3.0) * (q - vec2(cos(turn), sin(turn)) * far), 5.0, 0.09 + 0.07 * hash11(float(i) + 3.0), 0.42)));
        }
        return vec3(sum);
    }
    if (which == 10) return vec3(above(sin(a * 3.0 + log(max(r, 0.02)) * 5.5) + 0.1));                        // spiral
    if (which == 11) {                                                      // triangles, some missing
        vec2 p = vec2(q.x - q.y * 0.57735, q.y * 1.1547) * 2.7, c = floor(p), f = fract(p);
        float upper = step(1.0, f.x + f.y), chance = hash13(vec3(c, upper + 5.0));
        float edge = upper > 0.5 ? min(min(1.0 - f.x, 1.0 - f.y), f.x + f.y - 1.0) : min(min(f.x, f.y), 1.0 - f.x - f.y);
        return vec3(above(edge - 0.05) * step(0.3, chance));
    }
    if (which == 12) return vec3(smoothstep(0.36, 0.66, fbm(vec3(q * 2.6, 4.0))));                             // cloud
    if (which == 13) {                                                      // lines, none alike
        float at = q.y * 9.0, i = floor(at), h = hash11(i + 40.0);
        return vec3(above(0.08 + 0.26 * h - abs(fract(at) - 0.5)));
    }
    if (which == 14) return vec3(above(0.24 - abs(fract(r * 3.6) - 0.5)));                                     // rings
    if (which == 15) return vec3(above(cos(a * 12.0) - 0.15) * above(r - 0.2));                                // rays
    if (which == 16) {                                                      // honeycomb
        vec2 p = q * 3.4, half_ = vec2(0.5, 0.8660254), u = mod(p, 2.0 * half_) - half_, v = mod(p - half_, 2.0 * half_) - half_;
        vec2 c = abs(dot(u, u) < dot(v, v) ? u : v);
        return vec3(above(0.42 - max(c.x, dot(c, half_))));
    }
    if (which == 17) return vec3(above(sin(q.y * 16.0 + 1.6 * sin(q.x * 5.0) + 0.7 * sin(q.x * 11.0 + 2.0))));   // waves
    if (which == 18) {                                                      // water: light folded by ripples
        vec2 p = q * 2.6 + 0.25 * vec2(sin(q.y * 7.0), cos(q.x * 6.0));
        vec4 s = seeds(p + 2.7, 0.9), t = seeds(p * 1.7 + 11.3, 0.9);
        return vec3(0.12 + 1.1 * pow(1.0 - smoothstep(0.0, 0.42, s.y - s.x), 2.4) + 0.5 * pow(1.0 - smoothstep(0.0, 0.4, t.y - t.x), 2.4));
    }
    if (which == 19) return vec3(disc(q + vec2(0.08, 0.0), 0.78) * (1.0 - disc(q - vec2(0.26, 0.08), 0.66)));   // crescent
    if (which == 20) { vec2 c = abs(fract(q * 2.5 + 0.5) - 0.5); return vec3(above(0.34 - max(c.x, c.y)) * above(0.11 - min(c.x, c.y))); }   // crosses
    if (which == 21) { float at = floor(a / (2.0 * PI) * 8.0 + 0.5) * PI / 4.0; return vec3(disc(q - vec2(cos(at), sin(at)) * 0.7, 0.2)); }   // cones: one ring of small beams
    if (which == 22) return vec3(above(0.92 * abs(cos(a * 4.0)) - r) * above(r - 0.1) + disc(q, 0.06));       // petals
    if (which == 23) {                                                      // window, with its arch
        vec2 p = vec2(q.x, q.y + 0.08);
        float shape = max(above(0.5 - abs(p.x)) * above(0.66 - p.y) * above(p.y + 0.22), disc(p + vec2(0.0, 0.22), 0.5));
        float bars = above(abs(p.x) - 0.03) * above(abs(p.y + 0.22) - 0.025) * above(abs(p.y - 0.22) - 0.025);
        return vec3(shape * bars);
    }
    if (which == 24) {                                                      // maze of arcs
        vec2 p = q * 3.0, c = floor(p), f = fract(p);
        if (hash13(vec3(c, 3.0)) > 0.5) f.x = 1.0 - f.x;
        float far = min(abs(length(f) - 0.5), abs(length(f - 1.0) - 0.5));
        return vec3(above(0.17 - far));
    }
    return vec3(1.0);
}

void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    int level = p.y < 768 ? 0 : p.y < 1024 ? 1 : p.y < 1088 ? 2 : p.y < 1120 ? 3 : 4, size = 256 >> level;
    ivec2 low = p - ivec2(0, level == 0 ? 0 : level == 1 ? 768 : level == 2 ? 1024 : level == 3 ? 1088 : 1120);
    int which = low.x / size + (low.y / size) * (2048 / size) + 1;
    vec2 q = (vec2(low % size) + 0.5) / float(size) * 2.0 - 1.0;
    float wide = level == 0 ? 0.0045 : level == 1 ? 0.018 : level == 2 ? 0.05 : level == 3 ? 0.13 : 0.32;
    vec3 sum = vec3(0.0);
    float all = 0.0;
    const int N = 48;
    for (int i = 0; i < N; ++i) {
        float r = sqrt((float(i) + 0.5) / float(N)), a = float(i) * 2.39996323, part = level == 0 ? 1.0 : 1.0 - 0.8 * r * r;
        vec2 at = q + vec2(cos(a), sin(a)) * r * wide * (level == 0 ? 1.0 : 1.5);
        sum += gobo(which, at) * part;
        all += part;
    }
    fragColor = vec4(sum / all, 1.0);
}
