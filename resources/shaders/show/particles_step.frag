#version 330 core
// One step of the particles: one texel is one of them.
#include <show_common.glsl>
#include <particles.glsl>
uniform sampler2D placeTex;             // place, age in seconds
uniform sampler2D speedTex;             // speed, life in seconds (0 or less: for ever, and what is lost of it)
uniform sampler2D shapeATex;
uniform sampler2D shapeBTex;
uniform vec4 clock;                     // step, time, 1: first step, 1: there is a shape
uniform vec4 born;                      // from what, its size, life, speed
uniform vec3 origin;
uniform vec4 facing;                    // turn of the whole: x y z of the axis part, then the real part
uniform vec3 pullTo;
uniform vec4 air;                       // flow, size of the eddies, how far they have turned, swirl
uniform vec4 forces;                    // pull, gravity, blow, drag
uniform vec4 shaped;                    // hold, passage, foot of the shape
uniform mat4 shapeFrom;
uniform sampler2D currentTex;           // speeds of a fluid, y down, in heights of its picture
uniform vec4 carried;                   // how firmly it holds, its height in the scene, its width over its height
uniform vec3 carriedFrom;
uniform sampler2D pictureTex;           // the linked picture
uniform vec4 live;                      // 1: it is the first shape, 1: the second, its width, its height (the larger is 1)
uniform vec4 undone;                    // how far the shape is taken apart, how, how far the light parts come forward, half its width
layout(location = 0) out vec4 place;
layout(location = 1) out vec4 speed;

uint mixed(uint h) { h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u; return (h >> 22u) ^ h; }
float chance(uint i, uint salt) { return float(mixed(i * 747796405u + salt * 2891336453u) >> 8) / 16777215.0; }
vec3 chance3(uint i, uint salt) { return vec3(chance(i, salt), chance(i, salt + 1u), chance(i, salt + 2u)); }

vec3 potential(vec3 p) { return vec3(softNoise(p), softNoise(p + vec3(31.4, 11.7, 5.2)), softNoise(p + vec3(-17.3, 41.1, 23.9))); }
// Turning field without source nor sink: the particles never bunch up.
vec3 current(vec3 p) {
    const float e = 0.15;
    vec3 x = potential(p + vec3(e, 0, 0)) - potential(p - vec3(e, 0, 0));
    vec3 y = potential(p + vec3(0, e, 0)) - potential(p - vec3(0, e, 0));
    vec3 z = potential(p + vec3(0, 0, e)) - potential(p - vec3(0, 0, e));
    return vec3(y.z - z.y, z.x - x.z, x.y - y.x) / (2.0 * e);
}

vec3 faced(vec3 v) { return v + 2.0 * cross(facing.xyz, cross(facing.xyz, v) + facing.w * v); }

vec3 unfaced(vec3 v) { return v + 2.0 * cross(-facing.xyz, cross(-facing.xyz, v) + facing.w * v); }

vec3 birthPlace(uint i, uint turn, vec3 goal) {
    vec3 r = chance3(i, turn * 3u + 1u);
    float a = r.x * 2.0 * PI, wide = born.y * 0.5;
    int from = int(born.x + 0.5);
    if (from == 1) { float z = r.y * 2.0 - 1.0; return origin + vec3(vec2(cos(a), sin(a)) * sqrt(1.0 - z * z), z).xzy * wide * pow(r.z, 1.0 / 3.0); }
    if (from == 2) return origin + faced(vec3(cos(a), 0.0, sin(a))) * wide;
    if (from == 3) return origin + faced(vec3(cos(a), 0.0, sin(a))) * wide * sqrt(r.y);
    if (from == 4) return origin + faced(r - 0.5) * born.y;
    if (from == 6) {        // two arms around a heart
        float out1 = pow(r.y, 0.75), loose = chance(i, turn * 3u + 9u) - 0.5;
        a = floor(r.x * 2.0) * PI + 5.0 * pow(out1, 0.65) + loose * loose * sign(loose) * 5.0 - clock.y * 0.12;
        return origin + faced(vec3(cos(a) * out1, (r.z - 0.5) * 0.3 * exp(-3.5 * out1), sin(a) * out1)) * wide;
    }
    if (from == 5 && clock.w > 0.5) return goal;
    return origin;
}

// Place on the linked picture, and how light it is there, from -0.5 to 0.5.
vec4 livePlace(uint i) {
    vec2 on = onPicture(i);
    return vec4((on.x - 0.5) * live.z, (0.5 - on.y) * live.w, (chance(i, 90u) - 0.5) * 0.004, lightOf(textureLod(pictureTex, on, 0.0)) - 0.5);
}

// Takes the shape apart: moves a particle away from its place, and says how much of it is lost.
float takeApart(inout vec3 own, uint i, float luck) {
    vec3 r = chance3(i, 80u);
    int way = int(undone.y + 0.5);
    if (way == 0) {             // the wind, from one side to the other
        float turn = clamp(own.x / (2.0 * undone.w) + 0.5, 0.0, 1.0) * 0.8 + 0.2 * r.x;
        float gone = clamp((undone.x * 1.3 - turn) / 0.3, 0.0, 1.0);
        own += vec3(0.35 + 0.65 * r.y, 0.3 * (r.z - 0.3) + 0.08 * sin(own.x * 9.0 + 6.0 * gone), 0.45 * (r.x - 0.5)) * gone * gone;
        return gone;
    }
    if (way == 1) {             // a burst, all around
        float gone = smoothstep(0.0, 1.0, undone.x * 1.5 - 0.5 * luck);
        own += (own * 0.7 + normalize(r - 0.5 + 1e-4) * (0.25 + chance(i, 84u))) * gone;
        return 0.0;
    }
    float gone = clamp(undone.x * 1.5 - 0.5 * luck, 0.0, 1.0);      // a fall, slow at first
    own = vec3(own.x + (r.x - 0.5) * 0.3 * gone, mix(own.y, shaped.z + 0.05 * r.y * r.y, gone * gone), own.z + (r.z - 0.5) * 0.3 * gone);
    return 0.0;
}

void main() {
    ivec2 at = ivec2(gl_FragCoord.xy);
    uint i = uint(at.y * 1024 + at.x);
    vec4 was = texelFetch(placeTex, at, 0), going = texelFetch(speedTex, at, 0);
    vec3 p = was.xyz, v = going.xyz;
    float dt = clock.x, luck = chance(i, 0u), age = was.w + dt;
    float life = born.z > 0.0 ? born.z * (0.5 + luck) : 0.0;
    vec3 goal = vec3(0.0);
    float lost = 0.0;
    if (clock.w > 0.5) {
        // Every particle leaves in its turn for the second shape.
        float passage = smoothstep(0.0, 1.0, shaped.y * 1.5 - 0.5 * luck);
        vec4 held = live.x + live.y > 0.5 ? livePlace(i) : vec4(0.0);
        held = mix(live.x > 0.5 ? held : texelFetch(shapeATex, at, 0), live.y > 0.5 ? held : texelFetch(shapeBTex, at, 0), passage);
        vec3 own = held.xyz + vec3(0.0, 0.0, held.w * undone.z);
        if (undone.x > 0.0) lost = takeApart(own, i, luck);
        goal = (shapeFrom * vec4(own, 1.0)).xyz;
    }
    if (clock.z > 0.5 || (life > 0.0 && age > life)) {
        uint turn = uint(clock.y * 60.0) + 1u;
        p = birthPlace(i, turn, goal);
        v = normalize(chance3(i, turn + 50u) - 0.5 + 1e-4) * born.w * (0.4 + 0.9 * chance(i, turn + 60u));
        age = clock.z > 0.5 ? life * chance(i, 61u) : 0.0;
    }
    vec3 force = air.x > 0.0 ? current(p / air.y + vec3(0.0, 0.0, air.z)) * air.x * 2.0 : vec3(0.0);
    vec3 to = pullTo - p;
    float far = max(length(to), 1.0);
    to /= far;
    force += to * forces.x + vec3(0.0, -forces.y, 0.0) + cross(faced(vec3(0.0, 1.0, 0.0)), -to) * air.w;
    v += force * dt;
    if (forces.z > 0.0) v += (-to + (chance3(i, 7u) - 0.5) * 1.2) * forces.z * (0.4 + luck);
    v *= exp(-forces.w * dt);
    if (carried.x > 0.0) {
        vec3 own = unfaced(p - carriedFrom);
        vec2 on = vec2(own.x / carried.z, -own.y) / carried.y + 0.5;
        if (all(greaterThan(on, vec2(0.0))) && all(lessThan(on, vec2(1.0)))) {
            // Along the sheet of the fluid only: what comes and goes in depth stays free.
            vec2 flow = textureLod(currentTex, on, 0.0).xy * carried.y;
            vec3 across = faced(vec3(0.0, 0.0, 1.0));
            v += (faced(vec3(flow.x, -flow.y, 0.0)) - (v - across * dot(v, across))) * (1.0 - exp(-8.0 * carried.x * dt));
        }
    }
    if (clock.w > 0.5 && shaped.x > 0.0) {
        // A spring that never overshoots.
        float stiff = shaped.x * shaped.x * 90.0 * (0.5 + luck);
        v += ((goal - p) * stiff - v * 2.0 * sqrt(stiff)) * min(dt, 0.02);
    }
    p += v * dt;
    place = vec4(p, age);
    speed = vec4(v, life > 0.0 ? life : -lost);
}
