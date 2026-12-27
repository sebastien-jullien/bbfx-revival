// Shapes made by calculation, in a box of size 1. Each function gives the distance to the nearest surface.
uniform vec4 sculpt;                    // shape, form (0 to 1), detail (0 to 1), time in beats
uniform vec4 sculptMore;                // steps, sound, hits, melting
uniform mat4 inverseViewProj;
uniform mat4 inverseWorld;
uniform mat4 world;
uniform mat4 viewProj;

float melt(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / max(k, 1e-4); return min(a, b) - h * h * k * 0.25; }
mat2 spun(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }
float boxOf(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float ringOf(vec3 p, float wide, float thick) { return length(vec2(length(p.xz) - wide, p.y)) - thick; }

bool coloured = true;                   // the colour of a point is only worth finding once, on the surface
// Drops that run into each other. The node says where they are: worked out here, for every pixel, they took most of the time.
uniform vec4 dropAt[12];                // centre, size
uniform int dropCount;
float drops(vec3 p, out float trap) {
    float d = 1e3, k = 0.06 + 0.2 * sculptMore.w;
    trap = 0.0;
    for (int i = 0; i < dropCount; ++i) {
        float one = length(p - dropAt[i].xyz) - dropAt[i].w;
        if (coloured) trap = mix(trap, fract(float(i) * 0.618), clamp(exp(-max(one, 0.0) * 30.0), 0.0, 1.0));
        d = melt(d, one, k);
    }
    return d;
}
// A ball whose surface rises in points with the sound, like a magnetic liquid.
float spikes(vec3 p, out float trap) {
    float r = length(p), t = sculpt.w * 0.12;
    vec3 n = p / max(r, 1e-4);
    n.xz = spun(t) * n.xz;
    float count = floor(mix(5.0, 14.0, sculpt.z)), high = 0.0;
    float lat = asin(clamp(n.y, -1.0, 1.0)), rows = count, row = floor((lat / PI + 0.5) * rows);
    float around = max(floor(cos((row + 0.5) / rows * PI - PI * 0.5) * count * 2.0), 1.0);
    float lon = (atan(n.z, n.x) / (2.0 * PI) + 0.5) * around;
    vec2 f = vec2(fract(lon) - 0.5, fract((lat / PI + 0.5) * rows) - 0.5);
    float tip = exp(-dot(f, f) * 14.0), luck = hash12(vec2(floor(lon), row));
    high = 0.03 + 0.12 * sculpt.y + 0.16 * sculptMore.y * soundBand(luck) + 0.06 * sculptMore.z;
    trap = tip;
    // Tall points lean almost along the way: small steps there, whole ones as long as the longest point is out of reach.
    float lean = high * count / max(r, 0.15), most = 0.03 + 0.12 * sculpt.y + 0.16 * sculptMore.y + 0.06 * sculptMore.z;
    return max((r - 0.24 - high * tip) / sqrt(1.0 + lean * lean), r - 0.25 - most);
}
// The surface that parts space in two equal mazes, cut in a ball.
float maze(vec3 p, out float trap) {
    float f = mix(9.0, 30.0, sculpt.z), t = sculpt.w * 0.4;
    vec3 q = p * f + vec3(0.0, t, 0.0);
    float g = dot(sin(q), cos(q.yzx)), r = length(p);
    float thick = 0.12 + 0.6 * sculpt.y + 0.5 * sculptMore.y * soundBand(clamp(r * 2.0, 0.0, 1.0));
    trap = 0.5 + 0.5 * sin(q.x * 0.5 + q.y * 0.3);
    return max((abs(g) - thick) / f * 0.62, r - 0.46);
}
float knot(vec3 p, out float trap) {
    // A tube wound on a ring, several times over.
    float turns = 2.0 + floor(sculpt.z * 3.0), a = atan(p.z, p.x), d = 1e3, t = sculpt.w * 0.25;
    trap = 0.0;
    vec2 q = vec2(length(p.xz) - 0.3, p.y);
    float round_ = 0.5 * (turns * 2.0 + 1.0);
    for (int i = 0; i < 2; ++i) {
        float b = (a + 2.0 * PI * float(i)) * round_ * 0.5 + t;
        vec2 c = 0.11 * vec2(cos(b), sin(b)) * (1.0 - 0.35 * sculpt.y);
        float one = length(q - c) - (0.03 + 0.035 * sculpt.y) * (1.0 + sculptMore.y * soundBand(fract(a / (2.0 * PI) + 0.5 * float(i))));
        if (one < d) { d = one; trap = fract(b / (2.0 * PI)); }
    }
    return d * 0.6;
}
// A tower that twists on itself.
float tower(vec3 p, out float trap) {
    float t = sculpt.w * 0.2, turn = p.y * mix(2.0, 11.0, sculpt.y) + t;
    vec3 q = p;
    q.xz = spun(turn) * q.xz;
    float rows = 4.0 + floor(sculpt.z * 10.0), row = floor((p.y + 0.5) * rows), inside = fract((p.y + 0.5) * rows) - 0.5;
    float wide = 0.15 + 0.07 * hash11(row + 1.0) + 0.12 * sculptMore.y * soundBand((row + 0.5) / rows);
    trap = (row + 0.5) / rows;
    float d = boxOf(vec3(q.x, inside / rows, q.z), vec3(wide, 0.36 / rows, wide)) - 0.008;
    d = min(d, boxOf(vec3(q.x, p.y, q.z), vec3(0.09, 0.46, 0.09)));
    return d * mix(0.75, 0.4, sculpt.y);
}
// Rings turning one inside the other.
float rings(vec3 p, out float trap) {
    int n = 3 + int(sculpt.z * 5.0);
    float d = 1e3, t = sculpt.w * 0.3;
    trap = 0.0;
    for (int i = 0; i < n; ++i) {
        float f = float(i), wide = 0.44 - f * (0.34 / float(n)), thick = 0.05 / float(n) * (1.4 + 3.0 * sculpt.y) * (1.0 + 1.5 * sculptMore.y * soundBand(f / float(n)));
        p.xy = spun(t * (1.0 + 0.2 * f) + f) * p.xy;
        p.yz = spun(t * 0.7 + f * 0.8) * p.yz;
        float one = boxOf(vec3(length(p.xz) - wide, p.y, 0.0), vec3(thick * 0.5, thick * 1.6, 1.0)) - 0.004;
        if (one < d) { d = one; trap = f / float(n); }
    }
    float heart = length(p) - 0.055 * (1.0 + sculptMore.z * 0.6);
    if (heart < d) { d = heart; trap = 1.0; }
    return d * 0.9;
}
// Bars crossing in every direction, cut in a cube that rounds into a ball.
float lattice(vec3 p, out float trap) {
    float n = 3.0 + floor(sculpt.z * 6.0), t = sculpt.w * 0.15;
    vec3 q = p;
    q.xz = spun(t) * q.xz;
    float outer = mix(boxOf(q, vec3(0.31)), length(q) - 0.42, sculpt.y);
    vec3 c = q * n;
    vec3 cell = floor(c + 0.5);
    c -= cell;
    float luck = hash13(cell), thick = 0.09 + 0.2 * sculptMore.y * soundBand(luck);
    float bars = min(length(c.xy), min(length(c.yz), length(c.zx))) - thick;
    bars = melt(bars, length(c) - thick * 2.1, 0.12);
    trap = luck;
    return max(bars / n * 0.7, outer);
}
// A bush of branches that part in four again and again, its tips swelling with the sound.
float coral(vec3 p, out float trap) {
    float t = sculpt.w * 0.35, open_ = 0.3 + 0.5 * sculpt.y + 0.07 * sin(t), high = 0.09, thick = 0.05, d = 1e3;
    int n = 4 + int(sculpt.z * 4.0);
    trap = 0.0;
    p.y += 0.4;
    for (int i = 0; i < n; ++i) {
        float level = float(i) / float(n - 1), swell = i == n - 1 ? 1.0 + 0.7 * sculptMore.y * soundBand(clamp(length(p.xz) * 3.0, 0.0, 1.0)) + 0.4 * sculptMore.z : 1.0;
        vec3 q = p;
        q.y -= clamp(q.y, 0.0, high);
        float one = melt(length(q) - thick, length(p - vec3(0.0, high, 0.0)) - thick * 1.35 * swell, 0.02);
        if (one < d) trap = level;
        d = melt(d, one, 0.03);
        p.y -= high;
        p.xz = abs(spun(0.8 + 0.5 * float(i)) * p.xz);
        p.xz = spun(-PI * 0.25) * p.xz;                 // towards the middle of the quarter
        p.xy = spun(open_ + 0.05 * sin(t * 1.7 + float(i))) * p.xy;
        high = i == 0 ? 0.2 : high * 0.8;
        thick *= 0.76;
    }
    return d * 0.6;
}
// The power fractal: a flower of flowers.
float bulb(vec3 p, out float trap) {
    float power = mix(3.0, 9.0, sculpt.y) + 0.6 * sculptMore.y * uSound.x, dr = 1.0, r = 0.0, t = sculpt.w * 0.1;
    p *= 2.5;
    vec3 z = p;
    trap = 1.0;
    int n = 4 + int(sculpt.z * 5.0);
    for (int i = 0; i < n; ++i) {
        r = length(z);
        if (r > 2.0) break;
        float a = acos(clamp(z.y / max(r, 1e-5), -1.0, 1.0)) * power, b = atan(z.z, z.x) * power + t;
        float high = pow(r, power - 1.0);
        dr = high * power * dr + 1.0;
        z = high * r * vec3(sin(a) * cos(b), cos(a), sin(a) * sin(b)) + p;
        trap = min(trap, dot(z, z));
    }
    return 0.5 * log(max(r, 1e-5)) * r / dr / 2.5 * 0.85;
}
// A cube emptied over and over.
float sponge(vec3 p, out float trap) {
    float d = boxOf(p, vec3(0.32)), scale = 1.0 / 0.32, t = sculpt.w * 0.12;
    int n = 2 + int(sculpt.z * 3.0);
    trap = 0.0;
    vec3 q = p * scale;
    scale = 1.0;
    for (int i = 0; i < n; ++i) {
        vec3 a = mod(q * scale, 2.0) - 1.0;
        scale *= 3.0;
        float open = 1.0 + 0.35 * sculpt.y * sin(t * 3.0 + float(i)) + 0.5 * sculptMore.y * soundBand(float(i) / float(n));
        vec3 r = abs(1.0 - 3.0 * abs(a));
        float hole = (min(max(r.x, r.y), min(max(r.y, r.z), max(r.z, r.x))) - open) / scale * 0.32;
        if (hole > d) { d = hole; trap = float(i + 1) / float(n); }
    }
    return d;
}
// A throat to fly through: its folds run towards the eye, petals press in with the sound.
float tunnel(vec3 p, out float trap) {
    float t = sculpt.w * 0.25, many = mix(4.0, 13.0, sculpt.z), along = p.z * many - t * 2.0, r = length(p.xy);
    float a = atan(p.y, p.x) + p.z * 7.0 * sculpt.y + 0.35 * sin(t * 0.5 + p.z * 3.0);
    float sides = 5.0 + floor(sculpt.z * 4.0), petal = 0.5 + 0.5 * cos(a * sides + 0.9 * sin(along * 1.7));
    float fold = 0.5 + 0.5 * cos(2.0 * PI * along + 1.4 * petal), deep = 0.36 / many;
    fold = fold * fold * (3.0 - 2.0 * fold);
    fold *= 1.0 - smoothstep(0.38, 0.49, abs(p.z));      // the last fold dies out before the end: cut in two, its edge would be ragged
    float level = min(soundBand(clamp(abs(p.z) * 1.6, 0.0, 1.0)) * sculptMore.y + 0.5 * sculptMore.z, 1.5);
    float inside = 0.40 - 0.045 * petal * (1.0 + 1.2 * level) - deep * fold * (0.7 + 0.5 * petal + 0.6 * level);
    inside += 0.006 * sin(a * sides * 4.0 + along * 5.0) * (1.0 - fold);            // fine veins in the hollows
    trap = clamp(fold * (0.55 + 0.45 * petal), 0.0, 1.0);
    return (inside - r) * mix(0.42, 0.34, sculpt.z);
}
// From cube to ball to diamond.
float gem(vec3 p, out float trap) {
    float t = sculpt.w * 0.15;
    p.xz = spun(t) * p.xz;
    p.xy = spun(t * 0.6) * p.xy;
    vec3 q = abs(p);
    float cube = boxOf(p, vec3(0.26)) - 0.01, ball = length(p) - 0.34, diamond = (q.x + q.y + q.z - 0.44) * 0.577;
    float f = sculpt.y * 2.0, d = f < 1.0 ? mix(cube, ball, f) : mix(ball, diamond, f - 1.0);
    // Cuts run over it.
    float n = 3.0 + floor(sculpt.z * 9.0);
    vec3 c = abs(fract(p * n + 0.5) - 0.5) / n;
    float cut = min(c.x, min(c.y, c.z));
    trap = hash13(floor(p * n + 0.5));
    d -= 0.05 * sculptMore.y * soundBand(trap);
    return (d + 0.012 * (1.0 - smoothstep(0.0, 0.006, cut))) * 0.7;
}

float shapeAt(vec3 p, out float trap) {
    int which = int(sculpt.x + 0.5);
    if (which == 0) return drops(p, trap);
    if (which == 1) return spikes(p, trap);
    if (which == 2) return maze(p, trap);
    if (which == 3) return knot(p, trap);
    if (which == 4) return tower(p, trap);
    if (which == 5) return rings(p, trap);
    if (which == 6) return lattice(p, trap);
    if (which == 7) return coral(p, trap);
    if (which == 8) return bulb(p, trap);
    if (which == 9) return sponge(p, trap);
    if (which == 10) return tunnel(p, trap);
    return gem(p, trap);
}

/// Path of the pixel through the box: `from` + `way` * t, in the space of the shape.
bool pathInBox(vec4 clip, out vec3 from, out vec3 way, out float enter, out float leave) {
    vec2 at = clip.xy / clip.w;
    vec4 a = inverseViewProj * vec4(at, -1.0, 1.0), b = inverseViewProj * vec4(at, 1.0, 1.0);
    vec3 near = (inverseWorld * vec4(a.xyz / a.w, 1.0)).xyz;
    way = mat3(inverseWorld) * (b.xyz * a.w - a.xyz * b.w) * sign(a.w);
    way = normalize(way);
    from = near;
    vec3 t0 = (-0.5 - from) / way, t1 = (0.5 - from) / way, low = min(t0, t1), high = max(t0, t1);
    enter = max(max(low.x, max(low.y, low.z)), 0.0);
    leave = min(high.x, min(high.y, high.z));
    return leave > enter;
}
/// Ball around the shapes that leave the corners of the box empty.
float ballOf(int which) {
    if (which == 1) return 0.28 + 0.12 * sculpt.y + 0.16 * sculptMore.y + 0.06 * sculptMore.z;
    // Outside this distance the power fractal always runs away, whatever the number of turns.
    if (which == 8) return min(0.5, exp2(1.0 / (mix(3.0, 9.0, sculpt.y) + 0.6 * sculptMore.y * uSound.x - 1.0)) / 2.5 + 0.004);
    return which == 2 ? 0.465 : 0.0;
}
/// Drops: from the first one the pixel comes near to, to the last. Twelve of them melting at one point reach 0.76 of the melting further.
bool nearDrops(vec3 from, vec3 way, inout float enter, inout float leave) {
    float more = 0.76 * (0.06 + 0.2 * sculptMore.w) + 0.0005, first = 1e3, last = -1e3;
    for (int i = 0; i < dropCount; ++i) {
        vec3 c = from - dropAt[i].xyz;
        float wide = dropAt[i].w + more, b = dot(c, way), h = b * b - dot(c, c) + wide * wide;
        if (h < 0.0) continue;
        h = sqrt(h);
        first = min(first, -b - h);
        last = max(last, -b + h);
    }
    enter = max(enter, first);
    leave = min(leave, last);
    return leave > enter;
}
/// Walks to the surface. `t` is where it is; false if the pixel goes past the shape.
bool walk(vec3 from, vec3 way, float enter, float leave, int steps, float pixel, inout float t, out float trap) {
    trap = 0.0;
    if (int(sculpt.x + 0.5) == 0 && !nearDrops(from, way, enter, leave)) { t = enter; return false; }
    t = enter;
    float ball = ballOf(int(sculpt.x + 0.5));
    if (ball > 0.0) {
        float b = dot(from, way), h = b * b - dot(from, from) + ball * ball;
        if (h < 0.0) return false;
        h = sqrt(h);
        t = max(t, -b - h);
        leave = min(leave, -b + h);
        if (t > leave) return false;
    }
    // Steps a little longer than what is known to be empty; when two of them do not overlap, back to where it was sure.
    float stretch = 1.35, known = 0.0, made = 0.0;
    bool found = false;
    coloured = false;
    for (int i = 0; i < steps; ++i) {
        float d = shapeAt(from + way * t, trap);
        if (stretch > 1.0 && d + known < made) { t += known - made; stretch = 1.0; known = made = 0.0; continue; }
        if (d < max(pixel * t, 0.0004)) { found = true; break; }
        known = d;
        made = d * stretch;
        t += made;
        if (t > leave) {
            if (stretch == 1.0 || t - made + known > leave) break;
            t += known - made; stretch = 1.0; known = made = 0.0;       // the long step may have jumped over the last wall
        }
        if (i == steps - 1) found = shapeAt(from + way * t, trap) < 0.006;
    }
    coloured = true;
    if (found) shapeAt(from + way * t, trap);
    return found;
}
