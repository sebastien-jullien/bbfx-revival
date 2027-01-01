// Light on a surface: metal, roughness, varnish, thin film, seen in every light of the scene.
struct Surface {
    vec3 at, normal, view;
    vec3 color, glow;
    float metal, rough, hidden;         // hidden: 1 in the open, 0 in a crease
    float varnish, film, clear;         // clear: glass, 0 to 1
    float mirror;                       // 0 to 1: how much the floor picture shows
};

vec3 filmColor(float cosine, float strength) {
    // Interference of a thin film: the hue slides with the angle.
    vec3 wave = 0.5 + 0.5 * cos(2.0 * PI * (vec3(1.0, 0.86, 0.72) * (1.6 + 2.4 * (1.0 - cosine)) + vec3(0.0, 0.33, 0.62)));
    return mix(vec3(1.0), wave * wave * 2.2, strength);
}
float ggx(float nh, float a) { float d = nh * nh * (a * a - 1.0) + 1.0; return a * a / (PI * d * d + 1e-7); }
float seen(float nl, float nv, float a) { float k = a * 0.5; return 0.25 / ((nl * (1.0 - k) + k) * (nv * (1.0 - k) + k)); }
vec2 splitSum(float nv, float rough) {
    vec4 r = rough * vec4(-1.0, -0.0275, -0.572, 0.022) + vec4(1.0, 0.0425, 1.04, -0.04);
    float a004 = min(r.x * r.x, exp2(-9.28 * nv)) * r.x + r.y;
    return vec2(-1.04, 1.04) * a004 + r.zw;
}

vec3 mirrorPicture(Surface s) {
    vec4 p = uMirrorViewProj * vec4(s.at + s.normal * 0.0, 1.0);
    vec2 uv = p.xy / p.w * 0.5 + 0.5;
    // The relief of the floor bends the picture.
    uv += s.normal.xz * vec2(0.06, 0.12);
    float level = s.rough * 7.0;
    vec2 blur = exp2(level) * uScreen.zw * 0.5;
    vec3 sum = textureLod(mirrorTex, uv, level).rgb * 2.0;
    sum += textureLod(mirrorTex, uv + blur, level).rgb + textureLod(mirrorTex, uv - blur, level).rgb;
    sum += textureLod(mirrorTex, uv + vec2(blur.x, -blur.y), level).rgb + textureLod(mirrorTex, uv + vec2(-blur.x, blur.y), level).rgb;
    return toLinear(sum / 6.0);
}

#include <field.glsl>
#include <field_surface.glsl>

vec3 lit(Surface s, vec2 pixel) {
    float nv = clamp(dot(s.normal, s.view), 1e-3, 1.0), rough = clamp(s.rough, 0.045, 1.0), a = rough * rough;
    vec3 base = mix(vec3(0.04), s.color, s.metal) * filmColor(nv, s.film);
    vec3 body = s.color * (1.0 - s.metal) * (1.0 - s.clear);

    // From everywhere.
    vec3 bounce = reflect(-s.view, s.normal);
    vec2 part = splitSum(nv, rough);
    vec3 shine = around(bounce, rough);
    if (s.mirror > 0.0 && uCounts.z > 0.0) shine = mix(shine, mirrorPicture(s), s.mirror);
    float open = clamp(pow(nv + s.hidden, exp2(-16.0 * a - 1.0)) - 1.0 + s.hidden, 0.0, 1.0);
    vec3 once = base * part.x + part.y;
    vec3 more = 1.0 + base * (1.0 / max(part.x + part.y, 1e-3) - 1.0);         // light bounced several times in the roughness
    vec3 result = body * softLight(s.normal) * s.hidden + shine * once * more * open + s.glow;
    if (s.clear > 0.0) {
        vec3 through = refract(-s.view, s.normal, 0.75);
        result += around(through, rough * 0.7) * s.color * s.clear * (1.0 - part.y);
    }
    float coat = 0.0;
    if (s.varnish > 0.0) {
        coat = s.varnish * (0.04 + 0.96 * pow(1.0 - nv, 5.0));
        result = result * (1.0 - coat) + around(bounce, 0.05) * coat;
    }

    // From each lamp.
    float turn = pixelNoise(pixel) * 2.0 * PI;
    for (int i = 0; i < int(uCounts.x); ++i) {
        if (!touches(i, s.at, s.normal)) continue;
        vec3 l, light = lightAt(i, s.at, l);
        float nl = dot(s.normal, l);
        if (nl <= 0.0 || dot(light, vec3(1.0)) < 1e-5) continue;
        vec3 h = normalize(l + s.view);
        float nh = clamp(dot(s.normal, h), 0.0, 1.0), vh = clamp(dot(s.view, h), 0.0, 1.0);
        vec3 fresnel = base + (1.0 - base) * pow(1.0 - vh, 5.0);
        vec3 spark = fresnel * min(ggx(nh, a) * seen(nl, nv, a), 60.0);
        vec3 one = (body * (1.0 - fresnel) / PI + spark) * nl;
        if (s.varnish > 0.0) one = one * (1.0 - coat) + s.varnish * min(ggx(nh, 0.01) * seen(nl, nv, 0.01), 60.0) * (0.04 + 0.96 * pow(1.0 - vh, 5.0)) * nl;
        one *= light * PI;
        // The shadow last, and only where the lamp shows.
        int slot = int(uLightMore[i].y);
        if (slot >= 0 && dot(one, vec3(1.0)) > 2e-4) {
            // Read from above the surface, by as much as the soft edge is wide there: otherwise a slanted ground shades itself.
            float wide = slot == 0 ? 3.5 : 5.0;
            float above = max(0.25 * (1.0 - nl), (wide + 1.0) * shadowTexel(i, s.at) * sqrt(1.0 - min(nl * nl, 1.0)));
            one *= shadowAt(slot, s.at + s.normal * (0.05 + above), turn, 12, wide);
        }
        result += one;
    }
    if (uField.x > 0.0) result += fieldLight(s, nv, a, base, body, coat, turn);
    return result;
}
