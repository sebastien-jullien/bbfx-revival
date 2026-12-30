// Flat shapes with sharp edges, at any size: GraphicNode.cpp fills `g`. Lengths: 1 is the height of the picture, y goes up.
uniform vec4 g[26];
// 0, 2: shape (-1: none), size, how many, filled part     1, 3: x, y, turn, phase
// 4: shape of the picture, crossing, tiles, flags (1 every other tile the other way round, 2 colours swapped, 4 see-through)
// 5: bulge, wave, crests, their phase     6: sound, use of the linked picture (1 size, 2 fill, 3 ground, 4 size with light and dark swapped), its shape, 1 / zoom
// 7: colour     8: second colour     9: ground     10 to 25: the notes, from the lowest to the highest
uniform sampler2D pictureTex;

vec2 gHere;                     // where this point is in the picture
mat2 gBack;                     // from the shape back to the picture
float gAspect;

float note(float x) {
    x = clamp(x, 0.0, 1.0) * 63.0;
    int i = int(x), j = min(i + 1, 63);
    return mix(g[10 + (i >> 2)][i & 3], g[10 + (j >> 2)][j & 3], fract(x));
}
/// The linked picture covers everything, without being stretched.
vec4 pictureHere(vec2 p) {
    vec2 fit = g[6].z > gAspect ? vec2(gAspect / g[6].z, 1.0) : vec2(1.0, g[6].z / gAspect);
    return textureLod(pictureTex, 0.5 + vec2(p.x / gAspect, -p.y) * fit, 0.0);
}

/// Filled part of one element: its own note makes it grow, the linked picture gives its size.
/// `middle` leads to the middle of the element, `wide` is its width.
float filled(float part, vec2 middle, float wide, float place) {
    part *= 1.0 + g[6].x * 1.5 * note(place);
    int use = int(g[6].y + 0.5);
    if (use == 1 || use == 4) {
        float light = 0.0;
        for (int i = 0; i < 5; ++i) {
            vec4 c = pictureHere(gHere + gBack * (middle + vec2(i == 1 ? 1 : i == 2 ? -1 : 0, i == 3 ? 1 : i == 4 ? -1 : 0) * wide * 0.27));
            light += luma(c.rgb) * c.a * 0.2;
        }
        part *= (luma(g[7].rgb) >= luma(g[9].rgb)) == (use == 1) ? light : 1.0 - light;
    }
    return clamp(part, 0.0, 1.0);
}
/// Distance to bands that come back every 1: `part` of them is filled, around `middle`.
float bands(float u, float middle, float part) {
    if (part >= 0.999) return -1e3;
    if (part <= 0.001) return 1e3;
    return abs(fract(u - middle + 0.5) - 0.5) - part * 0.5;
}

/// Part of this point the shape covers. `pixel`: width of a point of the image.
float shapeAt(vec2 p, vec4 what, vec4 where, float pixel) {
    int kind = int(what.x + 0.5);
    float size = max(what.y, 1e-3), many = max(what.z, 1.0), part = what.w, phase = where.w, d = 1e3, c = cos(where.z), s = sin(where.z);
    mat2 turn = mat2(c, s, -s, c), scale = gBack;
    vec2 q = transpose(turn) * (p - where.xy);
    gBack = scale * turn;
    float cell = size / many;
    if (kind <= 1) {                                                // discs one inside the other, rings
        float r = length(q), most = size * 0.5, wide = most / many;
        if (kind == 0 && many < 1.5) d = r - most * (1.0 + g[6].x * 0.5 * note(0.08));
        else {
            float u = r / wide - phase, rank = floor(u) + phase + 0.5;
            vec2 out1 = r > 1e-5 ? q / r : vec2(1.0, 0.0);
            part = filled(part, out1 * ((rank + 0.5 - part * 0.5) * wide - r), wide, rank / many);
            d = max(bands(u, 1.0 - part * 0.5, part) * wide, r - most);
        }
    } else if (kind == 2) {                                         // stripes
        float u = q.x / cell - phase, middle = (floor(u) + 0.5 + phase) * cell;
        part = filled(part, vec2(middle - q.x, 0.0), cell, 0.5 + middle / gAspect);
        d = bands(u, 0.5, part) * cell;
    } else if (kind == 3) {                                         // checks
        vec2 e = (abs(fract((q / cell + vec2(2.0 * phase, 0.0)) * 0.5) - 0.5) - 0.25) * 2.0 * cell;
        d = max(min(e.x, e.y), -max(e.x, e.y));
    } else if (kind == 4) {                                         // dots
        vec2 u = q / cell - vec2(phase, 0.0), base = floor(u - 0.5);
        for (int i = 0; i < 4; ++i) {
            vec2 at = base + vec2(i & 1, i >> 1) + 0.5 + vec2(phase, 0.0), middle = at * cell - q;
            float full = filled(part, middle, cell, 0.5 + at.x * cell / gAspect);
            if (full > 0.001) d = min(d, length(middle) - 0.70711 * sqrt(full) * cell);
        }
    } else if (kind == 5) {                                         // triangles, all pointing up
        float side = cell * 1.1547005, row = floor(q.y / cell);
        for (int i = 0; i < 2; ++i) {
            float line = row + float(i), high = q.y / cell - line, u = q.x / side - phase - 0.5 * mod(line, 2.0), across = fract(u) - 0.5;
            vec2 middle = vec2(-across * side, (1.0 / 3.0 - high) * cell);
            float full = filled(part, middle, cell, 0.5 + (q.x + middle.x) / gAspect);
            if (full > 0.001) d = min(d, max((abs(across) - 0.5 * (1.0 - high)) * cell, -high * cell) + (1.0 - sqrt(full)) * cell / 3.0);
        }
    } else if (kind == 6) {                                         // rays
        many = floor(many + 0.5);
        float r = length(q), u = atan(q.y, q.x) / (2.0 * PI) * many - phase, middle = (floor(u) + 0.5 + phase) / many * 2.0 * PI;
        part = filled(part, vec2(cos(middle), sin(middle)) * r - q, 2.0 * PI * r / many, mod(floor(u), many) / many);
        d = max(bands(u, 0.5, part) * 2.0 * PI * r / many, r - size * 0.5);
    } else {                                                        // grid
        vec2 u = q / cell - vec2(phase, 0.0), away = abs(fract(u + 0.5) - 0.5), at = floor(u + 0.5) + vec2(phase, 0.0);
        part = filled(part, away.x < away.y ? vec2(at.x * cell - q.x, 0.0) : vec2(0.0, at.y * cell - q.y), cell, 0.5 + q.x / gAspect);
        d = part > 0.001 ? (min(away.x, away.y) - part * 0.5) * cell : 1e3;
    }
    gBack = scale;
    return clamp(0.5 - d / pixel, 0.0, 1.0);
}

/// The whole picture at this place. The colour comes out as it was chosen.
vec4 graphicAt(vec2 p, float aspect) {
    int flags = int(g[4].w + 0.5), use = int(g[6].y + 0.5), crossing = int(g[4].y + 0.5);
    gHere = p;
    gBack = mat2(1.0 / g[6].w);
    gAspect = aspect;
    p.x += g[5].y * 0.1 * sin(2.0 * PI * (p.y * g[5].z - g[5].w));
    p *= (1.0 - g[5].x * (1.0 - smoothstep(0.0, 0.62, length(p)))) * g[6].w;
    float pixel = max(0.5 * (length(dFdx(p)) + length(dFdy(p))), 1e-6), other = 0.0, tiles = max(floor(g[4].z + 0.5), 1.0);
    if (tiles > 1.0) {
        vec2 u = p * tiles + 0.5;
        pixel *= tiles;
        gBack = mat2(1.0 / (tiles * g[6].w));
        if ((flags & 1) != 0) {
            vec2 e = (abs(fract(u * 0.5 + 0.25) - 0.5) - 0.25) * 2.0;
            other = clamp(0.5 - max(min(e.x, e.y), -max(e.x, e.y)) / pixel, 0.0, 1.0);
        }
        p = fract(u) - 0.5;
    }
    float a = shapeAt(p, g[0], g[1], pixel), b = g[2].x > -0.5 ? shapeAt(p, g[2], g[3], pixel) : 0.0;
    a = mix(a, 1.0 - a, other);

    vec3 first = g[7].rgb, second = g[8].rgb, ground = g[9].rgb;
    if ((flags & 2) != 0) { vec3 kept = first; first = ground; ground = kept; }
    float whole = 1.0;
    if (use == 2 || use == 3) {
        vec4 c = pictureHere(gHere);
        if (use == 2) { first = c.rgb; whole = c.a; } else ground = mix(ground, c.rgb, c.a);
    }
    float one = a * (1.0 - b) * whole, two = crossing == 0 ? b * (1.0 - a) : crossing == 1 ? b : crossing == 2 ? a * b : 0.0;
    if ((flags & 4) == 0) return vec4(first * one + second * two + ground * max(1.0 - one - two, 0.0), 1.0);
    return vec4((first * one + second * two) / max(one + two, 1e-4), min(one + two, 1.0));
}
