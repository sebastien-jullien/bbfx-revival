#version 330 core
// Farther, the small beams have melted: the picture of the panel, carried through the air and blurred as it goes.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
#include <field_air.glsl>
#include <field_panel.glsl>
void main() {
    Ray ray = rayHere();
    Panel p = panelHere(ray);
    keepInside(p, p.reach * 0.96, ray);
    float size = ray.end - ray.start;
    if (size <= 0.0) discard;
    Veil veil = veilOf(p.slot, ray, shownBy(p, ray));
    // One point for each blur met on the way: a sharp picture needs more of them.
    float wideA = max(p.lens + p.tangent * (p.z + p.gz * ray.start), 0.5), wideB = max(p.lens + p.tangent * (p.z + p.gz * ray.end), 0.5);
    float met = length(p.g) * size / max(sqrt(wideA * wideB), 1.0);
    int steps = clamp(int(met * 1.6) + 8, 8, 22);
    float jitter = pixelNoise(gl_FragCoord.xy);
    float ratio = wideB / wideA, slope = log(ratio);
    bool even = abs(ratio - 1.0) < 0.05;
    vec3 sum = vec3(0.0);
    float lit = veil.here ? -1.0 : 1.0;             // the shadow, read on one step out of two
    for (int i = 0; i < steps; ++i) {
        float x = (float(i) + jitter) / float(steps), grown = even ? 1.0 : pow(ratio, x);
        float t = ray.start + size * (even ? x : (grown - 1.0) / (ratio - 1.0)), part = even ? size : size * slope * grown / (ratio - 1.0);
        float z = p.z + p.gz * t, wide = beamAt(p, z, t), melted = 1.0 - apart(wide);
        if (melted <= 0.0) continue;
        vec3 at = ray.from + ray.way * t, light = cellsBlurred(p.tiles, p.more, p.last, p.a + p.g * t, max(p.lens + p.tangent * z, 1.0));
        if (veil.here && (lit < 0.0 || (i & 1) == 0)) lit = throughVeil(veil, t);
        sum += light * (lit * melted * part * panelFade(p, z) * throughMist(t) * dustAt(at, i));
    }
    fragColor = vec4(min(sum * (forceOf(p.more) * p.air * phaseOf(-dot(ray.way, p.way)) * AIR * uAirMore.y / float(steps)), vec3(200.0)), 0.0);
}
