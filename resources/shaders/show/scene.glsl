// Everything a picture shares: the camera, the time, the lights, their shadows, the surroundings.
// Filled once per view by StageLight.cpp; the layout there must match this one.
const int MAX_LIGHTS = 24;
layout(std140) uniform BbfxScene {
    mat4 uViewProj;             // world to screen, first row on top
    mat4 uInvViewProj;
    mat4 uMirrorViewProj;       // the same for the picture seen in the floor
    mat4 uShadow[5];            // world to shadow map: the sun, then four spots
    vec4 uEye;                  // camera, w: far plane
    vec4 uScreen;               // width, height, 1/width, 1/height
    vec4 uTime;                 // seconds, beats, seconds since the last picture, 1: the mist is already laid
    vec4 uCounts;               // lights, shadow map texel, mirror on, surroundings on
    vec4 uAround;               // surroundings: cos and sin of their turn, strength, last level
    vec4 uAmbient;              // plain light from everywhere, w: 0
    vec4 uAir;                  // mist colour, w: density, negative for the exp2 type
    vec4 uGround;               // ground mist: density, height, drift, patches
    vec4 uAirMore;              // start of the mist, dust in the beams, height of the ground, the sky shows
    vec4 uSoft[9];              // soft light of the surroundings, spherical harmonics
    vec4 uLightPlace[MAX_LIGHTS];   // position, kind: 0 sun, 1 bulb, 2 spot
    vec4 uLightPath[MAX_LIGHTS];    // direction, cosine of the edge
    vec4 uLightColor[MAX_LIGHTS];   // light, cosine of the full part
    vec4 uLightMore[MAX_LIGHTS];    // reach, shadow (-1: none), pattern, beam
    vec4 uBands[16];            // the sound, from the lowest to the highest: 64 levels from 0 to 1
    vec4 uSound;                // low, middle, high, how full the music is
    vec4 uHits;                 // kick, snare, hat: 1 on the hit, then falling; 0
    vec4 uField;                // fixtures (field.glsl): how many lamps, where they start, height of the first shadows in their map, where the other shadows are
    vec4 uFieldMore;            // first shell of the view, shells in a doubling, width of a pixel at a distance of 1, where the cells start
};
layout(binding = 10) uniform samplerCube aroundTex;
layout(binding = 11) uniform sampler2DShadow shadowTex;
layout(binding = 12) uniform sampler2D mirrorTex;

/// How much mist stands before this distance. Written negative, the density is the one of the exp2 type: it thickens faster with distance.
float mistBefore(float far) {
    float thick = abs(uAir.w) * max(far - uAirMore.x, 0.0);
    return uAir.w < 0.0 ? thick * thick : thick;
}

/// Part of the light of a floating thing that crosses the mist up to the eye, as the screen shows it.
/// Solid things are veiled all together, later: 1 for them.
float seenThrough(vec3 at) {
    if (uTime.w < 0.5) return 1.0;
    return pow(exp(-mistBefore(length(at - uEye.xyz))), 1.0 / 2.2);
}

/// Level of the sound at x: 0 the lowest note, 1 the highest.
float soundBand(float x) {
    x = clamp(x, 0.0, 1.0) * 63.0;
    int i = int(x), j = min(i + 1, 63);
    return mix(uBands[i >> 2][i & 3], uBands[j >> 2][j & 3], fract(x));
}
vec3 turned(vec3 d) { return vec3(d.x * uAround.x + d.z * uAround.y, d.y, -d.x * uAround.y + d.z * uAround.x); }
/// Surroundings seen in a direction; `rough` from 0 to 1.
vec3 around(vec3 direction, float rough) {
    if (uCounts.w == 0.0) return vec3(0.0);
    return textureLod(aroundTex, turned(direction), rough * uAround.w).rgb * uAround.z;
}
vec3 softLight(vec3 n) {
    if (uCounts.w == 0.0) return uAmbient.rgb;
    vec3 d = turned(n);
    vec3 sum = uSoft[0].rgb + uSoft[1].rgb * d.y + uSoft[2].rgb * d.z + uSoft[3].rgb * d.x + uSoft[4].rgb * d.x * d.y
             + uSoft[5].rgb * d.y * d.z + uSoft[6].rgb * (3.0 * d.z * d.z - 1.0) + uSoft[7].rgb * d.x * d.z + uSoft[8].rgb * (d.x * d.x - d.y * d.y);
    return max(sum, vec3(0.0)) * uAround.z + uAmbient.rgb;
}

// Patterns cut into a spot: q goes from -1 to 1 across the beam.
float goboPattern(int which, vec2 q) {
    float r = length(q), a = atan(q.y, q.x), t = uTime.x;
    if (which == 1) return smoothstep(0.25, 0.35, abs(fract(q.x * 3.0 + 0.5) - 0.5) * 2.0);                        // bars
    if (which == 2) { vec2 c = fract(q * 3.0) - 0.5; return 1.0 - smoothstep(0.26, 0.34, length(c)); }              // dots
    if (which == 3) return smoothstep(0.35, 0.65, softNoise(vec3(q * 3.5, t * 0.15)) + 0.1);                          // foliage
    if (which == 4) {                                                                                               // rose window
        float petals = mix(0.4, 1.0, smoothstep(0.0, 0.16, abs(sin(a * 6.0)) * r - 0.04));
        float rings = smoothstep(0.03, 0.06, abs(r - 0.42)) * smoothstep(0.03, 0.06, abs(r - 0.78));
        return max(petals * rings, 1.0 - smoothstep(0.14, 0.17, r));
    }
    if (which == 5) return smoothstep(0.3, 0.6, 0.5 + 0.5 * sin(a * 3.0 + r * 9.0 - t * 1.5));                      // spiral
    if (which == 6) return smoothstep(0.55, 0.7, 0.5 + 0.5 * cos(a * 8.0 + t * 0.4)) + 1.0 - smoothstep(0.1, 0.2, r); // rays
    return 1.0;
}

vec3 shadowPlace(int slot, vec3 at) { vec4 p = uShadow[slot] * vec4(at, 1.0); return p.xyz / p.w; }
bool insideShadow(int slot, vec3 p) {
    vec2 low = slot == 0 ? vec2(0.0) : vec2(0.5 + 0.25 * float((slot - 1) & 1), 0.5 * float((slot - 1) >> 1) * uField.z);
    vec2 size = slot == 0 ? vec2(0.5, uField.z) : vec2(0.25, 0.5 * uField.z);
    vec2 edge = 3.0 * uCounts.y * vec2(0.5, uField.z);
    return all(greaterThan(p.xy, low + edge)) && all(lessThan(p.xy, low + size - edge)) && p.z < 1.0;
}
/// Part of a light that arrives, with soft edges.
float shadowAt(int slot, vec3 at, float turn, int taps, float wide) {
    vec3 p = shadowPlace(slot, at);
    if (!insideShadow(slot, p)) return 1.0;
    // The middle and four points on the rim first: when they agree, there is no edge here.
    float sum = texture(shadowTex, p);
    for (int i = 0; i < 4; ++i) {
        float a = float(i) * 0.5 * 3.14159265 + turn;
        sum += texture(shadowTex, vec3(p.xy + vec2(cos(a), sin(a)) * vec2(0.5, uField.z) * wide * uCounts.y, p.z));
    }
    if (sum < 0.001 || sum > 4.999) return sum * 0.2;
    sum = 0.0;
    for (int i = 0; i < taps; ++i) {
        float r = sqrt((float(i) + 0.5) / float(taps)), a = float(i) * 2.39996323 + turn;
        sum += texture(shadowTex, vec3(p.xy + vec2(cos(a), sin(a)) * vec2(0.5, uField.z) * r * wide * uCounts.y, p.z));
    }
    return sum / float(taps);
}

/// Width of one point of the shadow map, where it meets `at`.
float shadowTexel(int i, vec3 at) {
    if (uLightPlace[i].w < 0.5) return uLightColor[i].w;
    float c = max(uLightPath[i].w, 0.05);
    return 4.24 * uCounts.y * dot(at - uLightPlace[i].xyz, uLightPath[i].xyz) * sqrt(1.0 - c * c) / c;
}
/// Can light `i` touch a surface at all? Told without a root or a division: most lamps of a rig light elsewhere.
bool touches(int i, vec3 at, vec3 n) {
    vec4 place = uLightPlace[i], path = uLightPath[i];
    if (place.w < 0.5) return dot(n, path.xyz) < 0.0;
    vec3 to = place.xyz - at;
    if (dot(n, to) <= 0.0) return false;
    float far2 = dot(to, to), reach = uLightMore[i].x;
    if (reach > 0.0 && far2 >= reach * reach) return false;
    if (place.w < 1.5 || path.w <= 0.0) return true;
    float along = -dot(to, path.xyz);
    return along > 0.0 && along * along > path.w * path.w * far2;
}
/// Light `i` as it reaches a point: direction towards it, and its colour there, before shadows.
vec3 lightAt(int i, vec3 at, out vec3 towards) {
    vec4 place = uLightPlace[i], path = uLightPath[i], more = uLightMore[i];
    if (place.w < 0.5) { towards = -path.xyz; return uLightColor[i].rgb; }
    vec3 to = place.xyz - at;
    float far2 = max(dot(to, to), 0.01), far = sqrt(far2);
    towards = to / far;
    float strength = 1.0;
    if (more.x > 0.0) {
        float edge = clamp(1.0 - far2 * far2 / (more.x * more.x * more.x * more.x), 0.0, 1.0);
        strength = edge * edge / (1.0 + 12.0 * far2 / (more.x * more.x));
    }
    if (place.w > 1.5) {
        float inside = dot(-towards, path.xyz);
        strength *= smoothstep(path.w, max(uLightColor[i].w, path.w + 1e-4), inside);
        if (more.z > 0.5 && strength > 0.0) {
            vec3 side = normalize(abs(path.y) > 0.99 ? cross(path.xyz, vec3(1, 0, 0)) : cross(path.xyz, vec3(0, 1, 0)));
            vec3 flatOne = -towards / max(inside, 1e-3);
            float spread = sqrt(max(1.0 - path.w * path.w, 1e-6)) / max(path.w, 1e-3);
            strength *= goboPattern(int(more.z + 0.5), vec2(dot(flatOne, side), dot(flatOne, cross(side, path.xyz))) / spread);
        }
    }
    return uLightColor[i].rgb * strength;
}
