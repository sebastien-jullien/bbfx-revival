// Worlds without end, made by calculation. One unit is half the width of the free way, which runs along +z.
// A world is a row of cells: the node counts them, so that no number here ever grows with the distance travelled.
uniform vec4 worldKind;                 // which, form (0 to 1), detail (0 to 1), chance
uniform vec4 worldPlace;                // length of a cell, place in its cell, its number, place counted there and back over 256 units
uniform vec4 wayWide, wayTurn, wayFrom; // the four waves of the way: two across, two up
uniform vec4 worldMore;                 // how far one sees, sound, hits, part of a distance that is sure in spite of the bends
uniform mat4 intoWorld;                 // from the scene
const float CELLS = 1024.0;             // the row starts again after this many

bool coloured = true;                   // the skin of a point is only worth finding once, on the surface
vec4 skin = vec4(0.0);                  // share of the second colour, its place in the sound, its part of light, unused
vec3 heading = vec3(0.0);               // of the path being walked; 0 for a point alone
float gate = 1e3;                       // as far as this cell knows what lies ahead

float rest(float whole, float n) { return whole - n * floor((whole + 0.5) / n); }
float numbered(float cell) { return rest(cell + worldPlace.z, CELLS); }
vec2 wayAt(float z) { vec4 s = wayWide * sin(wayTurn * z + wayFrom); return vec2(s.x + s.y, s.z + s.w); }
float luckOf(vec3 cell) { return hash13(cell + vec3(0.5, 0.5, 0.5 + worldKind.w)); }
/// Noise whose grid follows the cells: `often` grid lines a unit, a whole number of them in a cell.
/// Its draws are ready in a texture: each point holds its own and those of its neighbours, across, up and both.
layout(binding = 13) uniform sampler3D grainTex;
const float GRAINS = 64.0;
ivec3 grainAt(vec3 line) { return ivec3(line + floor(worldKind.w * vec3(3.0, 7.0, 0.0))) & 63; }
float evenNoise(vec3 p, float often) {
    p *= often;
    vec3 i = floor(p), f = p - i;
    f = f * f * (3.0 - 2.0 * f);
    ivec3 at = grainAt(i + vec3(0.0, 0.0, mod(worldPlace.z * worldPlace.x * often, GRAINS)));
    vec4 a = mix(texelFetch(grainTex, at, 0), texelFetch(grainTex, ivec3(at.xy, (at.z + 1) & 63), 0), f.z);
    return mix(mix(a.x, a.y, f.x), mix(a.z, a.w, f.x), f.y);
}
/// The same, flat: `p.y` runs along the way.
float evenNoise2(vec2 p, float often, float more) {
    p *= often;
    vec2 i = floor(p), f = p - i;
    f = f * f * (3.0 - 2.0 * f);
    vec4 a = texelFetch(grainTex, grainAt(vec3(i.x, i.y + mod(worldPlace.z * worldPlace.x * often, GRAINS), more + 17.0)), 0);
    return mix(mix(a.x, a.y, f.x), mix(a.z, a.w, f.x), f.y);
}
/// How loud the note of this place is, 0 without sound.
float heard(float place) { return worldMore.y * soundBand(place); }

// ── Arches: a hall of columns under groined vaults, as wide as it is long ──
float arches(vec3 q) {
    const float SPAN = 3.0, WIDE = 1.25, SPRING = 0.3, GROUND = -1.1;
    float row = floor(q.z / SPAN), column = floor(q.x / SPAN + 0.5);
    vec2 c = vec2(q.x - column * SPAN, q.z - (row + 0.5) * SPAN), a = abs(c), b = 0.5 * SPAN - a;
    // Two rounds meeting in a point: the further apart their centres, the sharper the arch.
    float apart = 1.4 * worldKind.y, round_ = WIDE + apart, high = max(q.y - SPRING, 0.0), above = SPRING - q.y;
    float across = round_ - length(vec2(a.x + apart, high)), along = round_ - length(vec2(a.y + apart, high));
    float vault = max(max(across, along), above);
    float bandA = max(max(across - 0.11, 1.32 - a.y), above), bandB = max(max(along - 0.11, 1.32 - a.x), above), band = min(bandA, bandB);
    float open = luckOf(vec3(column + 77.0, 3.0, numbered(row)));
    vault = max(vault, (open < 0.3 * worldKind.z ? 0.5 : 0.0) - length(c));                // some vaults are open to the sky
    float turn = atan(b.y, b.x), wide = 0.16 - 0.014 * worldKind.z * cos(turn * 16.0);
    float post = max(length(b) - wide, q.y - SPRING);
    float foot = min(max(max(b.x, b.y) - 0.24, abs(q.y - SPRING + 0.05) - 0.05), max(max(b.x, b.y) - 0.25, q.y - GROUND - 0.12));
    float ground = q.y - GROUND, d = min(min(min(vault, band), min(post, foot)), ground);
    if (coloured) {
        vec2 corner = vec2(floor(q.x / SPAN), floor(q.z / SPAN + 0.5));
        skin = vec4(0.0, luckOf(vec3(corner.x + 77.0, 5.0, numbered(corner.y))), 0.0, 0.0);
        if (d == band) skin.x = step(0.5, fract((bandA < bandB ? atan(high, a.x + apart) : atan(high, a.y + apart)) * round_ * 2.2));
        else if (d == post) {           // a level climbs in the hollows of the column
            float up = (q.y - GROUND) / (SPRING - GROUND);
            skin.z = smoothstep(0.2, 0.7, cos(turn * 8.0)) * (1.0 - smoothstep(0.0, 0.04, up - 0.15 - 0.9 * heard(skin.y)));
        } else if (d == ground) {
            vec2 tile = abs(fract(vec2(q.x, q.z) / 0.75 + 0.5) - 0.5) * 0.75;
            float joint = min(tile.x, tile.y);
            skin.x = 0.6 * mod(floor(q.x / 0.75) + floor(q.z / 0.75), 2.0);
            skin.z = 0.35 * (1.0 - smoothstep(0.008, 0.02, abs(abs(q.x) - 1.125))) * step(joint, 0.4);
        }
    }
    return d;
}

// ── Stairs: flights in every direction, each with its own up and down ──
float outerCorner(vec2 v) { v.x = -v.x; return length(max(v, 0.0)) + min(max(v.x, v.y), 0.0); }
float stairs(vec3 q) {
    const float SIDE = 4.0, HALF = 2.0;
    vec3 g = vec3(q.xy / SIDE + 0.5, q.z / SIDE), cell = floor(g), c = (g - cell - 0.5) * SIDE, b = HALF - abs(c);
    bool free_ = cell.x == 0.0 && cell.y == 0.0;
    float beam = 0.09 + 0.16 * worldKind.y, frame = min(max(b.x, b.y), min(max(b.y, b.z), max(b.z, b.x))) - beam, d = frame;
    if (coloured) skin = vec4(0.5, 0.5, 0.0, 0.0);
    if (!free_) {
        vec3 id = vec3(cell.xy + 57.0, numbered(cell.z)), luck = hash33(id + 0.5 + worldKind.w);
        int turn = int(luck.x * 2.999);
        vec3 s = turn == 0 ? c : turn == 1 ? c.yzx : c.zxy;
        if (luck.y < 0.5) s.x = -s.x;
        if (luck.z < 0.5) s.y = -s.y;
        float inside = max(abs(c.x), max(abs(c.y), abs(c.z))) - 1.96;
        float other = fract(luck.x * 57.0), wide = 0.75 + 0.5 * fract(luck.y * 31.0);
        if (other > 0.25) {             // a flight, from one edge of the cell to the one across
            float step_ = SIDE / (6.0 + floor(worldKind.z * 8.0));
            vec2 up = s.xy + HALF;
            up -= step_ * floor((up.x + up.y) * 0.5 / step_);
            float treads = min(outerCorner(up), outerCorner(up - step_)), slope = (s.x - s.y) * 0.7071;
            float flight = max(max(max(treads, slope - 0.5), abs(s.z) - wide), inside);
            float rail = max(max(abs(abs(s.z) - wide - 0.05) - 0.05, abs(slope + 0.05) - 0.42), inside);
            if (coloured) {
                skin = vec4(float(turn) * 0.5, luck.z, 0.0, 0.0);
                if (flight < min(rail, d)) skin.z = 1.0 - smoothstep(0.015, 0.03, min(length(up), length(up - step_)));
            }
            d = min(d, min(flight, rail));
        }
        if (other < 0.55) {             // a wall with an archway
            float hole = length(vec2(s.x, max(s.y - 0.1, 0.0))) - 1.15, wall = max(max(abs(s.z + 1.8) - 0.12, -hole), inside);
            if (coloured && wall < d) skin = vec4(float((turn + 1) % 3) * 0.5, luck.y, 1.0 - smoothstep(0.02, 0.05, abs(hole - 0.09)), 0.0);
            d = min(d, wall);
        }
    }
    // What the next cell holds is not known from here.
    if (heading != vec3(0.0)) {
        vec3 along = heading;
        vec4 lean = wayWide * wayTurn * cos(wayTurn * (q.z - worldPlace.y) + wayFrom);
        along.xy -= vec2(lean.x + lean.y, lean.z + lean.w) * heading.z;
        vec3 out_ = (sign(along) * HALF - c) / (along + vec3(equal(along, vec3(0.0))) * 1e-5);
        gate = max(free_ ? min(out_.x, out_.y) : min(out_.x, min(out_.y, out_.z)), 0.0) + 0.02;
    } else d = min(d, (free_ ? min(b.x, b.y) : min(b.x, min(b.y, b.z))) + 0.04);
    return d;
}

// ── Canyon: cliffs carved again and again, each hollow holding smaller ones ──
float canyon(vec3 q) {
    float side = q.x < 0.0 ? 11.0 : 23.0, high = q.y + 1.1;
    float wander = evenNoise2(vec2(side, q.z), 0.25, side) * 1.5 + evenNoise2(vec2(side, q.z), 0.75, side + 1.0) * 0.4;
    float ledge = floor(high / 1.3333), lean = mix(0.75, 0.12, worldKind.y);
    float wall = 1.25 + wander + lean * 1.3333 * ledge + 0.1 * lean * high - abs(q.x), d = wall * 0.9, size = 1.0;
    float hollow = 0.0;
    int count = 2 + int(worldKind.z * 3.0);
    vec3 p = q * 0.5 + vec3(0.5, 0.05, 0.0);
    for (int i = 0; i < count; ++i) {
        vec3 a = mod(p * size, 2.0) - 1.0;
        size *= 3.0;
        vec3 r = abs(1.0 - 3.0 * abs(a));
        float open = 1.0 + 0.25 * heard(float(i) / float(count)), hole = (min(max(r.x, r.y), min(max(r.y, r.z), max(r.z, r.x))) - open) / size * 2.0;
        if (hole > d) { d = hole; hollow = float(i + 1) / float(count); }
    }
    float ground = high + 0.015 * sin(q.z * 1.5707963 * 6.0 + q.x * 5.0);
    if (coloured) {
        float layer = floor(high * 4.5 + wander);
        skin = vec4(ground < d ? 0.9 : 0.75 * hash11(rest(layer, 64.0) + 3.0), fract(hollow * 0.7 + 0.13 * ledge), ground < d ? 0.0 : pow(hollow, 6.0), 0.0);
    }
    return min(d, ground);
}

// ── Caves: rooms opening on each other, with glowing veins ──
/// The rooms slowly slide aside along the way: no two stretches are alike.
vec2 wandering(float z) {
    float k = (worldPlace.z + z / worldPlace.x) * 0.25, i = floor(k), f = k - i;
    f = f * f * (3.0 - 2.0 * f);
    return mix(hash33(vec3(rest(i, CELLS * 0.25), 3.0, worldKind.w) + 0.5).xy, hash33(vec3(rest(i + 1.0, CELLS * 0.25), 3.0, worldKind.w) + 0.5).xy, f) * 7.0;
}
float caves(vec3 q) {
    const float WAVE = 0.7853982;       // twice the length of a cell
    vec3 w = vec3(q.xy + wandering(q.z), q.z + worldPlace.x * mod(worldPlace.z, 2.0)) * WAVE;
    float net = dot(sin(w), cos(w.yzx)), d = (mix(0.0, 0.95, worldKind.y) - net) / (1.75 * WAVE);
    d = -melt(-d, length(q.xy) - 1.42, 0.5);                // the way stays open
    float smooth_ = d;
    if (d < 0.7) {
        float broad = evenNoise(q, 1.5);
        d -= 0.3 * (broad - 0.25);
        if (d < 0.35) {
            float spikes = evenNoise2(q.xz, 3.0, 9.0);
            d -= worldKind.z * (0.09 * evenNoise(q, 4.0) + 0.3 * spikes * spikes * spikes * smoothstep(-0.4, 0.6, q.y));
            if (coloured) {
                float vein = abs(dot(sin(w * 3.0), cos(w.zxy * 3.0)));
                skin = vec4(smoothstep(0.35, 0.65, broad), fract(broad * 1.7), 1.0 - smoothstep(0.0, 0.10 + 0.25 * heard(fract(broad * 1.7)), vein), 0.0);
            }
        }
    }
    // Far from the rock, the bumps are only counted for the most they can take away.
    return max(max(d, 1.02 - length(q.xy)) * 0.58, smooth_ - 0.42);
}

// ── Towers: a city whose ground rolls up around the way ──
float towers(vec3 q) {
    const float PITCH = 2.0, AROUND = 12.0, GROUND = -1.2;
    float curl = worldKind.y * 2.0 * PI / (PITCH * AROUND), along = q.x, high = q.y - GROUND, narrow = 1.0, seam = 1e3;
    if (curl > 0.004) {
        vec2 from = vec2(q.x, high - 1.0 / curl);
        float far = length(from), turn = atan(from.x, -from.y);
        along = turn / curl;
        high = 1.0 / curl - far;
        narrow = clamp(far * curl, 0.1, 1.0);
        if (worldKind.y < 0.999) seam = (PI - abs(turn)) * far + 0.04;      // where the ground does not meet itself yet
    }
    float column = floor(along / PITCH + 0.5), row = floor(q.z / PITCH);
    vec3 c = vec3(along - column * PITCH, high, q.z - (row + 0.5) * PITCH);
    float id = worldKind.y > 0.999 ? mod(column + 0.5 * AROUND, AROUND) : column + 0.5 * AROUND;
    vec3 luck = hash33(vec3(id + 31.0, 7.0, numbered(row)) + 0.5 + worldKind.w);
    const float MOST = 4.2;
    float ground = high, d = 1e3, tall = 0.0, wide = 0.0;
    if (column != 0.0) {
        tall = min(0.4 + 2.6 * luck.x * luck.x + 0.5 * min(abs(column), 3.0) * luck.y + 1.4 * heard(luck.z), MOST - 0.5);
        wide = 0.5 + 0.18 * luck.y;
        vec3 half_ = vec3(wide, 0.5 * tall, 0.5 + 0.18 * luck.z);
        d = boxOf(c - vec3(0.0, half_.y, 0.0), half_);
        if (worldKind.z > 0.25) d = min(d, boxOf(c - vec3(0.0, half_.y + 0.25 * luck.z, 0.0), vec3(wide * 0.62, half_.y + 0.25 * luck.z, wide * 0.55)));
        if (worldKind.z > 0.6) d = min(d, boxOf(c - vec3(0.0, half_.y, 0.0), vec3(wide * 0.3, half_.y + 0.5 * luck.y, half_.z + 0.05)));
    }
    float next = 0.5 * PITCH - max(abs(c.x), abs(c.z)) + 0.31;              // the towers of the cells around are at least this far
    if (coloured) {
        skin = vec4(ground < d ? 0.0 : luck.y, luck.z, 0.0, 0.0);
        if (ground < d) {
            float middle = min(abs(c.x), 1e3);
            skin.x = 0.8 * step(0.76, max(abs(c.x), abs(c.z)));
            skin.z = column == 0.0 ? step(abs(abs(c.x) - 0.9), 0.02) + step(abs(c.x), 0.025) * step(0.5, fract(q.z * 1.5)) : 0.0;
        } else if (high < tall * 0.97) {
            // Windows: some lit, and a level that climbs with the note of the tower.
            vec2 at = vec2((abs(c.x) > wide - 0.005 ? c.z : c.x) * 6.0 + 0.5, high * 6.0), pane = floor(at), in_ = abs(fract(at) - 0.5);
            float lit_ = step(hash13(vec3(pane + 40.0, luck.x * 97.0)), 0.18 + 0.3 * worldKind.z), level = step(high, tall * min(1.2 * heard(luck.z), 1.0));
            skin.z = step(max(in_.x, in_.y * 0.85), 0.3) * max(lit_ * 0.55, level);
        }
    }
    d = min(min(min(d, ground), max(next, high - MOST)) * narrow, seam);
    return max(d, 1.02 - length(q.xy)) * 0.95;
}

// ── Dunes: sand to the horizon, standing stones and rings to fly through ──
float dunes(vec3 q) {
    float away = smoothstep(0.5, 6.0, abs(q.x)), d = q.y + 1.25;
    float tall = (0.8 + 3.4 * worldKind.y) * away;
    if (d < tall + 0.6) {
        float broad = evenNoise2(q.xz, 0.25, 2.0), ridge = 1.0 - abs(2.0 * evenNoise2(q.xz + vec2(broad * 0.8, 0.0), 0.5, 4.0) - 1.0);
        d -= tall * (0.62 * broad * broad + 0.38 * ridge * ridge * broad) * 1.25;
        if (d < 0.3) d -= worldKind.z * 0.022 * (1.0 + sin(q.z * 6.2831853 * 2.5 + q.x * 4.0 + 7.0 * broad)) * (0.4 + broad);
        d *= mix(0.95, 0.62, worldKind.y);
    } else d -= tall;
    float row = floor(q.z / 4.0), z = q.z - (row + 0.5) * 4.0, number = numbered(row);
    vec3 luck = hash33(vec3(q.x < 0.0 ? 3.0 : 5.0, 1.0, number) + 0.5 + worldKind.w);
    float stone = 1e3, ring = 1e3;
    if (luck.x < 0.35 + 0.65 * worldKind.z) {
        vec3 p = vec3(abs(q.x) - 2.3 - 2.4 * luck.y, q.y + 1.3, z);
        p.xz = spun(luck.z * 3.0) * p.xz;
        p.xy = spun((luck.z - 0.5) * 0.22) * p.xy;
        float up = 0.7 + 1.3 * luck.y + 1.2 * heard(luck.z);
        stone = boxOf(p - vec3(0.0, up * 0.5, 0.0), vec3(0.26, up, 0.13)) - 0.02;
    }
    float gateLuck = luckOf(vec3(9.0, 9.0, number));
    if (gateLuck < 0.2 + 0.3 * worldKind.z) ring = length(vec2(length(q.xy) - 2.0, z)) - 0.045 * (1.0 + 1.5 * heard(gateLuck));
    if (coloured) {
        skin = vec4(smoothstep(0.1, 1.6, q.y + 1.25), 0.3, 0.0, 0.0);
        if (ring < min(stone, d)) skin = vec4(0.0, gateLuck, 1.0, 0.0);
        else if (stone < d) skin = vec4(1.0, luck.z, 0.0, 0.0);
    }
    return min(min(d, min(stone, ring) * 0.95), max(2.0 - abs(z), 0.0) + 1.4);
}

/// Distance from a point to the nearest surface of the world.
float worldAt(vec3 p) {
    vec3 q = vec3(p.xy - wayAt(p.z), p.z + worldPlace.y);
    q *= 1.0 / (1.0 + 0.06 * worldMore.z);                  // everything jumps back a little on a hit
    int which = int(worldKind.x + 0.5);
    float d = which == 0 ? arches(q) : which == 1 ? stairs(q) : which == 2 ? canyon(q) : which == 3 ? caves(q) : which == 4 ? towers(q) : dunes(q);
    return d * worldMore.w;
}
/// Walks from `t` to the surface, or to where `wide` * t would touch it. False: nothing before the end of sight.
bool walk(vec3 from, vec3 way, int steps, float wide, inout float t) {
    heading = way;
    coloured = false;
    bool found = false, within = t == 0.0 && worldAt(from) < 0.0;   // an eye inside a wall looks out of it
    // Steps a little longer than the free room; if two rooms in a row do not touch, the step is taken again, shorter.
    float longer = 1.35, room = 0.0, stride = 0.0;
    for (int i = 0; i < steps && t < worldMore.x; ++i) {
        gate = 1e3;
        float d = worldAt(from + way * t), left = d - wide * t;
        if (within) { within = d < 0.0; t += max(abs(d), 0.03); continue; }
        if (stride > room + max(left, 0.0)) {
            t -= stride - room;
            stride = room;
            longer = 1.0;
            continue;
        }
        if (left < max(wide * t * 0.5, 0.0006)) { found = true; break; }
        room = min(left, gate);
        stride = left * longer < gate ? left * longer : room;
        t += stride;
        if (i == steps - 1) found = left < 0.02 + 0.03 * t;         // skimming along a wall: that wall, not a hole
    }
    heading = vec3(0.0);
    coloured = true;
    gate = 1e3;
    return found;
}
