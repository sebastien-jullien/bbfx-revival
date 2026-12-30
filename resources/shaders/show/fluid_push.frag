#version 330 core
// Everything that sets the fluid moving: jets, hand, eddies, weight of the ink, movement of a film.
#include <show_common.glsl>
#include <fluid.glsl>
uniform sampler2D speedTex;
uniform sampler2D curlTex;
uniform sampler2D inkTex;
uniform sampler2D watchTex;             // a film: its light now, and a moment before
uniform float dt;
uniform vec4 nature;                    // thickness, swirl, rise, stir
uniform vec4 film;                      // push, delay between the two lights, size of a cell across, down
uniform vec4 jets[8];                   // place, speed; places in heights of the picture
uniform float jetLevels[8];
uniform vec4 hand;                      // place, speed
uniform vec4 more;                      // width of a jet, time, seed, 1: a film pushes
uniform float calm;                     // a picture held whole quiets the fluid
in vec2 uv;
out vec4 fragColor;

vec2 towards(vec2 place) {
    vec2 d = uv * vec2(grid.z, 1.0) - place;
    if (grid.w > 1.5) d -= vec2(grid.z, 1.0) * round(d / vec2(grid.z, 1.0));
    return d;
}
float touch(vec2 place) { vec2 d = towards(place); return exp(-dot(d, d) / (more.x * more.x)); }
float eddy(vec2 p) { return softNoise(vec3(p * 3.0, more.y * 0.35 + more.z)) + 0.5 * softNoise(vec3(p * 6.5, more.y * 0.6 - more.z)); }

void main() {
    vec2 x = vec2(grid.x, 0.0), y = vec2(0.0, grid.y);
    vec2 v = textureLod(speedTex, uv, 0.0).xy;
    // Thick: neighbours hold each other back, and everything slows down.
    vec2 around = 0.25 * (textureLod(speedTex, uv + x, 0.0).xy + textureLod(speedTex, uv - x, 0.0).xy + textureLod(speedTex, uv + y, 0.0).xy + textureLod(speedTex, uv - y, 0.0).xy);
    v = mix(v, around, min(nature.x * 0.95, 0.95)) * exp(-dt * (0.12 + nature.x * nature.x * 6.0 + calm));
    // Eddies lose their strength on so coarse a grid: it is given back to them.
    float turn = textureLod(curlTex, uv, 0.0).x;
    vec2 to = vec2(abs(textureLod(curlTex, uv + x, 0.0).x) - abs(textureLod(curlTex, uv - x, 0.0).x), abs(textureLod(curlTex, uv + y, 0.0).x) - abs(textureLod(curlTex, uv - y, 0.0).x));
    to /= length(to) + 1e-4;
    v += dt * nature.y * 22.0 * turn * vec2(to.y, -to.x);
    v.y -= dt * nature.z * 3.0 * min(textureLod(inkTex, uv, 0.0).a, 2.0);
    if (nature.w > 0.0) {
        vec2 p = uv * vec2(grid.z, 1.0);
        const float e = 0.02;
        v += dt * nature.w * vec2(eddy(p + vec2(0.0, e)) - eddy(p - vec2(0.0, e)), eddy(p - vec2(e, 0.0)) - eddy(p + vec2(e, 0.0))) / (2.0 * e) * 0.35;
    }
    for (int i = 0; i < 8; ++i)
        if (jetLevels[i] > 0.0) v += (jets[i].zw - v) * (1.0 - exp(-24.0 * dt * jetLevels[i] * touch(jets[i].xy)));
    if (dot(hand.zw, hand.zw) > 1e-6) v += (hand.zw - v) * (1.0 - exp(-24.0 * dt * touch(hand.xy)));
    if (more.w > 0.5) {
        // Where the light slides along its own slope, something moves that way.
        vec2 l = textureLod(watchTex, uv + vec2(film.z, 0.0), 0.0).rg - textureLod(watchTex, uv - vec2(film.z, 0.0), 0.0).rg;
        vec2 h = textureLod(watchTex, uv + vec2(0.0, film.w), 0.0).rg - textureLod(watchTex, uv - vec2(0.0, film.w), 0.0).rg;
        vec2 slope = vec2(l.x + l.y, h.x + h.y) * 0.25 / film.w, now = textureLod(watchTex, uv, 0.0).rg;
        vec2 going = -(now.r - now.g) * slope / (dot(slope, slope) + 0.6) / film.y;
        float sure = smoothstep(0.015, 0.08, abs(now.r - now.g));
        v += (clamp(going * film.x, -3.0, 3.0) - v) * sure * (1.0 - exp(-12.0 * dt * min(film.x, 1.0)));
    }
    if (grid.w < 0.5) {         // closed: nothing goes through the borders
        if (uv.x < grid.x && v.x < 0.0 || uv.x > 1.0 - grid.x && v.x > 0.0) v.x = 0.0;
        if (uv.y < grid.y && v.y < 0.0 || uv.y > 1.0 - grid.y && v.y > 0.0) v.y = 0.0;
    }
    v *= 1.0 - smoothstep(0.3, 0.7, solidAt(uv));
    float fast = length(v);
    fragColor = held(vec4(sane(v * min(1.0, 4.0 / max(fast, 1e-4)), 4.0), 0.0, 1.0));
}
