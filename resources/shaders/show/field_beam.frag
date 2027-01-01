#version 330 core
// Light of one beam in the air, along the look through this point.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
#include <field_air.glsl>
flat in vec4 vApex;
flat in vec4 vWay;
flat in vec4 vLight;
flat in vec4 vRight;
flat in vec4 vUp;
flat in vec4 vMore;
out vec4 fragColor;
void main() {
    Ray ray = rayHere();
    vec3 o = ray.from - vApex.xyz;
    float c2 = 1.0 / (1.0 + vWay.w * vWay.w), dv = dot(ray.way, vWay.xyz), ov = dot(o, vWay.xyz);
    // Between the lens and the end of its reach.
    keepAbove(ov - vApex.w, dv, ray.start, ray.end);
    keepAbove(vApex.w + vLight.w * 0.96 - ov, -dv, ray.start, ray.end);
    if (ray.start >= ray.end) discard;
    float a = dv * dv - c2, b = dv * ov - dot(ray.way, o) * c2, c = ov * ov - dot(o, o) * c2, det = b * b - a * c;
    if (det <= 0.0) { if (c < 0.0 || a < 0.0) discard; }
    else {
        // Both crossings are kept on the lamp's side by the two planes above.
        det = sqrt(det);
        float t1 = (-b - det) / a, t2 = (-b + det) / a;
        if (a < 0.0) { ray.start = max(ray.start, min(t1, t2)); ray.end = min(ray.end, max(t1, t2)); }
        else if (dv > 0.0) ray.start = max(ray.start, max(t1, t2));
        else ray.end = min(ray.end, min(t1, t2));
    }
    float size = ray.end - ray.start;
    if (size <= 0.0) discard;
    Veil veil = veilOf(int(vMore.y), ray, 1.0);
    int gobo = int(vRight.w);
    // In a crowd, each beam needs less care: they cover one another.
    float crowd = smoothstep(120.0, 400.0, uField.x);
    int steps = gobo > 0 ? int(16.5 - 6.0 * crowd) : veil.here ? 12 : int(7.5 - 2.0 * crowd);
    float jitter = gobo > 0 || veil.here ? pixelNoise(gl_FragCoord.xy) : 0.5;
    // Points closer together where the beam is narrow: there it is brightest.
    float wideA = max(ov + ray.start * dv, 1e-3), wideB = max(ov + ray.end * dv, 1e-3), ratio = wideB / wideA, slope = log(ratio);
    bool even = abs(ratio - 1.0) < 0.02;
    vec3 sum = vec3(0.0);
    for (int i = 0; i < steps; ++i) {
        float x = (float(i) + jitter) / float(steps), grown = even ? 1.0 : pow(ratio, x);
        float t = ray.start + size * (even ? x : (grown - 1.0) / (ratio - 1.0)), part = even ? size : size * slope * grown / (ratio - 1.0);
        vec3 from = o + ray.way * t;
        float along = dot(from, vWay.xyz), past = max(along - vApex.w, 0.0), wide = along * vWay.w;
        vec2 q = vec2(dot(from, vRight.xyz), dot(from, vUp.xyz)) / wide;
        float r = length(q);
        vec3 light = vec3(1.0 - smoothstep(1.0 - vMore.x, 1.0, r));
        if (gobo > 0) light *= goboAt(gobo, q, vUp.w);
        // Bright at the lens, thinner as it spreads.
        light *= fadeOver(past, vLight.w) * vMore.z / wide;
        if (veil.here) light *= throughVeil(veil, t);
        sum += light * (part * throughMist(t) * dustAt(uEye.xyz + ray.way * t, i));
    }
    vec3 middle = o + ray.way * (ray.start + size * 0.5);
    float towards = -dot(ray.way, middle) / max(length(middle), 1e-3);
    fragColor = vec4(min(sum * vLight.rgb * (phaseOf(towards) * AIR * uAirMore.y / float(steps)), vec3(200.0)), 0.0);
}
