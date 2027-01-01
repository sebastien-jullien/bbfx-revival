#version 400 core
// The light in the air, drawn half size, laid over the picture. Where a thing covers a part of a point only, its light is known
// twice: up to that thing and up to what is behind. A point of the picture takes, from each neighbour, the one that stops where it does.
#include <show_common.glsl>
uniform sampler2D farTex;
uniform sampler2D nearTex;
uniform sampler2D splitTex;             // their two depths (field_split.frag)
uniform sampler2D depthTex;
in vec2 uv;
out vec4 fragColor;
void main() {
    ivec2 last = textureSize(farTex, 0) - 1;
    vec2 size = vec2(last + 1), at = uv * size - 0.5, f = fract(at);
    ivec2 low = ivec2(floor(at)) - 1;
    float here = 1.00001 - texelFetch(depthTex, ivec2(gl_FragCoord.xy), 0).r, whole = 0.0;
    vec3 sum = vec3(0.0);
    // A soft square of sixteen: melts the grain of the gobos without blurring the beams.
    vec4 wx = vec4((1.0 - f.x) * (1.0 - f.x) * (1.0 - f.x), 4.0 - 6.0 * f.x * f.x + 3.0 * f.x * f.x * f.x, 0.0, f.x * f.x * f.x) / 6.0;
    vec4 wy = vec4((1.0 - f.y) * (1.0 - f.y) * (1.0 - f.y), 4.0 - 6.0 * f.y * f.y + 3.0 * f.y * f.y * f.y, 0.0, f.y * f.y * f.y) / 6.0;
    wx.z = 1.0 - wx.x - wx.y - wx.w;
    wy.z = 1.0 - wy.x - wy.y - wy.w;
    // Away from any edge, all sixteen count: four readings between the points give the same sum.
    bool even = true;
    for (int k = 0; k < 4; ++k) {
        vec2 corner = (vec2(low + ivec2(k & 1, k >> 1) * 2) + 1.0) / size;
        // Far away, `there` and `here` are small: compared as parts of one another.
        vec4 low4 = 1.00001 - textureGather(splitTex, corner, 0), high4 = 1.00001 - textureGather(splitTex, corner, 1);
        even = even && all(lessThan(abs(low4 - here), 0.03 * max(low4, vec4(here)))) && all(lessThan(abs(high4 - here), 0.03 * max(high4, vec4(here))));
    }
    if (even) {
        vec2 a = vec2(wx.x + wx.y, wy.x + wy.y), first = (vec2(low) + 0.5 + vec2(wx.y, wy.y) / a) / size, second = (vec2(low) + 2.5 + vec2(wx.w, wy.w) / (1.0 - a)) / size;
        sum = (textureLod(farTex, first, 0.0).rgb * a.x + textureLod(farTex, vec2(second.x, first.y), 0.0).rgb * (1.0 - a.x)) * a.y
            + (textureLod(farTex, vec2(first.x, second.y), 0.0).rgb * a.x + textureLod(farTex, second, 0.0).rgb * (1.0 - a.x)) * (1.0 - a.y);
        whole = 1.0;
    } else for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i) {
        ivec2 place = clamp(low + ivec2(i, j), ivec2(0), last);
        vec2 there = 1.00001 - texelFetch(splitTex, place, 0).rg, apart = abs(there - here) / max(there, here);
        float part = wx[i] * wy[j] * (1.0 - smoothstep(0.03, 0.2, min(apart.x, apart.y))) + 1e-5;
        sum += (apart.x < apart.y ? texelFetch(nearTex, place, 0) : texelFetch(farTex, place, 0)).rgb * part;
        whole += part;
    }
    // Half a step of the screen, up or down: no bands in the dark haze.
    vec3 c = sum / whole;
    float chance = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    fragColor = vec4(max(c + (chance - 0.5) * 0.009 * sqrt(c), vec3(0.0)), 0.0);
}
