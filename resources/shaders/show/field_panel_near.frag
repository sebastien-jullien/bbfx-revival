#version 330 core
// Next to a panel, every cell is a thin beam. The look meets each one once, by its own formula: sharp, and without any grain.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
#include <field_air.glsl>
#include <field_panel.glsl>
void main() {
    Ray ray = rayTo(texelFetch(depthTex, ivec2(gl_FragCoord.xy), 0).r);       // full size: a single depth
    Panel p = panelHere(ray);
    keepInside(p, max(1.0 - p.lens, 0.0) / max(p.tangent, 1e-5), ray);
    float size = ray.end - ray.start;
    if (size <= 0.0) discard;
    float speed = length(p.g);
    vec3 sum = vec3(0.0);
    if (speed * size < 1.4) {
        // Looking along the beams: a few points, closer together at the lenses.
        const int N = 9;
        float wideA = p.lens + p.tangent * max(p.z + p.gz * ray.start, 0.0), wideB = p.lens + p.tangent * max(p.z + p.gz * ray.end, 0.0);
        bool even = abs(wideB - wideA) < 0.02;
        for (int i = 0; i < N; ++i) {
            float x = (float(i) + 0.5) / float(N), thin = 1.0 / mix(1.0 / wideA, 1.0 / wideB, x);
            float t = ray.start + size * (even ? x : (thin - wideA) / (wideB - wideA));
            float part = even ? size : size * thin * thin * abs(1.0 / wideA - 1.0 / wideB) / abs(wideB - wideA);
            float wide = beamAt(p, p.z + p.gz * t, t);
            sum += cellsAround(int(p.more.w), p.grid, p.steps, p.a + p.g * t, wide) * (apart(wide) * part / float(N));
        }
    } else {
        // Column after column, or row after row if the look runs that way.
        bool rows = abs(p.g.y) > abs(p.g.x);
        vec2 a = rows ? p.a.yx : p.a, g = rows ? p.g.yx : p.g, steps = rows ? p.steps.yx : p.steps;
        ivec2 grid = rows ? p.grid.yx : p.grid;
        float one = a.x + g.x * ray.start, two = a.x + g.x * ray.end;
        int low = max(int(ceil((min(one, two) - 1.0) / steps.x)), 0), high = min(int(floor((max(one, two) + 1.0) / steps.x)), grid.x - 1);
        int beside = int(1.0 / steps.y + 0.9);          // rows a small beam can reach: 1 in a square grid
        float slope = g.y / g.x, speed2 = speed * speed;
        for (int i = low; i <= high; ++i) {
            int near = int(floor((a.y + (float(i) * steps.x - a.x) * slope) / steps.y + 0.5));
            for (int j = max(near - beside, 0); j <= min(near + beside, grid.y - 1); ++j) {
                vec2 off = vec2(float(i), float(j)) * steps - a;
                float t = dot(off, g) / speed2, miss = (off.x * g.y - off.y * g.x) / speed;
                float wide = beamAt(p, p.z + p.gz * clamp(t, ray.start, ray.end), t), inside = 1.0 - miss * miss / (wide * wide);
                if (inside <= 0.0) continue;
                float half_ = wide * sqrt(inside) / speed;
                float from = clamp((ray.start - t) / half_ * 0.5 + 0.5, 0.0, 1.0), to = clamp((ray.end - t) / half_ * 0.5 + 0.5, 0.0, 1.0);
                float part = to * to * (3.0 - 2.0 * to) - from * from * (3.0 - 2.0 * from);
                if (part <= 0.0) continue;
                int cell = rows ? i * p.grid.x + j : j * p.grid.x + i;
                sum += fieldAt(int(p.more.w) + cell).rgb * (0.75 * inside / (wide * speed) * part * apart(wide));      // 1.5 / (PI wide²) times PI/2 wide / speed
            }
        }
    }
    float t = 0.5 * (ray.start + ray.end);
    vec3 at = ray.from + ray.way * t;
    Veil veil = veilOf(p.slot, ray, shownBy(p, ray));
    if (veil.here) sum *= throughVeil(veil, t);
    fragColor = vec4(min(sum * (p.air * phaseOf(-dot(ray.way, p.way)) * dustAt(at) * throughMist(t) * AIR * uAirMore.y), vec3(200.0)), 0.0);
}
