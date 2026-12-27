#version 330 core
// Air made visible: mist far away and on the ground, dust in the beams. Half size.
#include <show_common.glsl>
#include <scene.glsl>
uniform sampler2D depthTex;
uniform float steps;
in vec2 uv;
out vec4 fragColor;

// Distances where a ray crosses the cone of a spot.
bool crosses(vec3 from, vec3 way, int i, inout float start, inout float end) {
    vec3 o = from - uLightPlace[i].xyz, axis = uLightPath[i].xyz;
    float c2 = uLightPath[i].w * uLightPath[i].w, dv = dot(way, axis), ov = dot(o, axis);
    float a = dv * dv - c2, b = 2.0 * (dv * ov - dot(way, o) * c2), c = ov * ov - dot(o, o) * c2;
    float det = b * b - 4.0 * a * c;
    if (det < 0.0) return false;
    det = sqrt(det);
    float t1 = (-b - det) / (2.0 * a), t2 = (-b + det) / (2.0 * a);
    if (t1 > t2) { float t = t1; t1 = t2; t2 = t; }
    bool in1 = ov + t1 * dv > 0.0, in2 = ov + t2 * dv > 0.0;
    if (a > 0.0) {                      // steep ray: inside before the first or after the second crossing
        if (in1 && in2 && ov <= 0.0) { start = max(start, t1); end = min(end, t2); return start < end; }
        if (dv > 0.0) { if (in2) start = max(start, t2); else return false; }
        else { if (in1) end = min(end, t1); else return false; }
    } else {
        if (!in1 && !in2) return false;
        start = max(start, t1); end = min(end, t2);
    }
    return start < end;
}

void main() {
    float depth = textureLod(depthTex, uv, 0.0).r;
    vec4 p = uInvViewProj * vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec3 way = p.xyz / p.w - uEye.xyz;
    float far = length(way);
    way /= far;
    if (depth >= 1.0) far = min(far, 4000.0);
    float jitter = pixelNoise(gl_FragCoord.xy);
    vec3 added = vec3(0.0);

    // Mist: more of it with distance, and in patches along the ground.
    float mist = uAir.w * max(far - uAirMore.x, 0.0);
    if (uGround.x > 0.0) {
        float reach = min(far, 600.0), sum = 0.0;
        const int N = 10;
        for (int i = 0; i < N; ++i) {
            float t = (float(i) + jitter) / float(N);
            t = t * t * reach;
            vec3 q = uEye.xyz + way * t;
            float low = exp(-max(q.y - uAirMore.z, 0.0) / max(uGround.y, 0.01));
            float patchy = mix(1.0, smoothstep(0.25, 0.75, fbm(vec3(q.x, q.y * 2.0, q.z) / (uGround.y * 2.5) + uTime.x * uGround.z * vec3(0.12, 0.02, 0.07))) * 1.8, uGround.w);
            sum += low * patchy * 2.0 * (float(i) + 0.5) / float(N * N) * reach;
        }
        mist += sum * uGround.x;
    }
    if (depth >= 1.0 && uAirMore.w > 0.0) mist *= 1.0 - 0.94 * smoothstep(0.0, 0.3, way.y);     // a sky is veiled near the horizon only
    float passes = exp(-mist);
    vec3 air = toLinear(uAir.rgb);
    if (uCounts.w > 0.0) air *= 0.25 + 0.75 * clamp(luma(around(way, 1.0)) * 2.0, 0.0, 2.0);
    added += air * (1.0 - passes);

    // Beams.
    int count = int(steps);
    for (int i = 0; i < int(uCounts.x); ++i) {
        float beam = uLightMore[i].w;
        if (beam <= 0.0) continue;
        float reach = uLightMore[i].x > 0.0 ? uLightMore[i].x : 400.0, start = 0.0, end = far;
        int kind = int(uLightPlace[i].w + 0.5);
        if (kind == 2) {
            if (!crosses(uEye.xyz, way, i, start, end)) continue;
            end = min(end, start + 2.0 * reach);
        } else if (kind == 1) {
            float near = dot(uLightPlace[i].xyz - uEye.xyz, way);
            start = max(near - reach * 0.6, 0.0); end = min(far, near + reach * 0.6);
            if (start >= end) continue;
        } else end = min(far, 400.0);
        int slot = int(uLightMore[i].y);
        float hop = (end - start) / float(count);
        vec3 sum = vec3(0.0);
        for (int k = 0; k < count; ++k) {
            vec3 q = uEye.xyz + way * (start + (float(k) + jitter) * hop), l;
            vec3 light = lightAt(i, q, l);
            if (slot >= 0) light *= texture(shadowTex, shadowPlace(slot, q)) * (insideShadow(slot, shadowPlace(slot, q)) ? 1.0 : 0.0) + (insideShadow(slot, shadowPlace(slot, q)) ? 0.0 : 1.0);
            float dust = 0.55 + 0.9 * softNoise(q * 0.06 + uTime.x * vec3(0.05, -0.12, 0.04));
            sum += light * dust;
        }
        vec3 l;
        lightAt(i, uEye.xyz + way * (start + end) * 0.5, l);
        float forward = dot(way, l), phase = 0.35 + 0.65 * pow(0.5 + 0.5 * forward, 3.0) * 2.0;     // brighter towards the lamp
        added += sum * hop * beam * phase * 0.004 * uAirMore.y;
    }
    fragColor = vec4(min(added, vec3(200.0)), passes);
}
