#version 330 core
// Smooth edges (after T. Lottes' FXAA), grain, and a trace of noise that hides the 8-bit steps.
#include <show_common.glsl>
uniform sampler2D imageTex;
uniform float smoothing;
uniform float grain;
uniform float seed;
uniform float master;                   // light of the whole picture, 1: as it is
uniform float dither;                   // 0: exact colours stay exact
in vec2 uv;
out vec4 fragColor;

float light(vec2 at) { return sqrt(max(luma(textureLod(imageTex, at, 0.0).rgb), 0.0)); }

vec3 smoothed(vec2 texel) {
    vec3 here = textureLod(imageTex, uv, 0.0).rgb;
    float m = sqrt(max(luma(here), 0.0));
    float n = light(uv - vec2(0, texel.y)), s = light(uv + vec2(0, texel.y)), e = light(uv + vec2(texel.x, 0)), w = light(uv - vec2(texel.x, 0));
    float high = max(m, max(max(n, s), max(e, w))), low = min(m, min(min(n, s), min(e, w))), range = high - low;
    if (range < max(0.032, high * 0.1)) return here;
    float nw = light(uv - texel), se = light(uv + texel), ne = light(uv + vec2(texel.x, -texel.y)), sw = light(uv + vec2(-texel.x, texel.y));

    float horizontal = abs(nw + sw - 2.0 * w) + 2.0 * abs(n + s - 2.0 * m) + abs(ne + se - 2.0 * e);
    float vertical = abs(nw + ne - 2.0 * n) + 2.0 * abs(w + e - 2.0 * m) + abs(sw + se - 2.0 * s);
    bool flat_ = horizontal >= vertical;
    float one = flat_ ? n : w, two = flat_ ? s : e, stepSize = flat_ ? texel.y : texel.x;
    float g1 = abs(one - m), g2 = abs(two - m), gradient = max(g1, g2) * 0.25, side;
    if (g1 >= g2) { stepSize = -stepSize; side = 0.5 * (one + m); } else side = 0.5 * (two + m);

    vec2 at = uv + (flat_ ? vec2(0, stepSize * 0.5) : vec2(stepSize * 0.5, 0)), along = flat_ ? vec2(texel.x, 0) : vec2(0, texel.y);
    vec2 a = at - along, b = at + along;
    float endA = light(a) - side, endB = light(b) - side;
    bool doneA = abs(endA) >= gradient, doneB = abs(endB) >= gradient;
    const float hop[8] = float[](1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 4.0, 8.0);
    for (int i = 0; i < 8 && !(doneA && doneB); ++i) {
        if (!doneA) { a -= along * hop[i]; endA = light(a) - side; doneA = abs(endA) >= gradient; }
        if (!doneB) { b += along * hop[i]; endB = light(b) - side; doneB = abs(endB) >= gradient; }
    }
    float toA = flat_ ? uv.x - a.x : uv.y - a.y, toB = flat_ ? b.x - uv.x : b.y - uv.y;
    bool nearA = toA < toB;
    float shift = ((nearA ? endA : endB) < 0.0) != (m < side) ? 0.5 - min(toA, toB) / (toA + toB) : 0.0;
    float mean = (2.0 * (n + s + e + w) + nw + ne + sw + se) / 12.0;
    float lone = smoothstep(0.0, 1.0, clamp(abs(mean - m) / range, 0.0, 1.0));
    shift = max(shift, lone * lone * 0.75);
    return textureLod(imageTex, uv + (flat_ ? vec2(0, shift * stepSize) : vec2(shift * stepSize, 0)), 0.0).rgb;
}

void main() {
    vec2 texel = 1.0 / vec2(textureSize(imageTex, 0));
    vec3 color = textureLod(imageTex, uv, 0.0).rgb;
    if (smoothing > 0.0) color = mix(color, smoothed(texel), smoothing);
    float a = hash13(vec3(gl_FragCoord.xy, seed)), b = hash13(vec3(gl_FragCoord.yx + 17.0, seed + 3.0));
    if (grain > 0.0) color += (a + b - 1.0) * grain * 0.16 * (1.0 - 0.6 * clamp(luma(color), 0.0, 1.0));
    fragColor = vec4(color * master + (a - b) / 255.0 * dither, 1.0);
}
