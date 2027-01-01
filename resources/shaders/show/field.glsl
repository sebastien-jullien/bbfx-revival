// The fixtures of a rig, any number of them: beams, panels made of many small beams, glowing tubes (StageField.cpp).
// fieldTex: what each cell of the view sees, the lists of lamps, the lamps, the colours of their cells, their shadows.
// fieldPictures: the gobos and the panels, each at several blurs.
layout(binding = 14) uniform sampler2D fieldTex;
layout(binding = 15) uniform sampler2D fieldPictures;
const ivec3 FIELD_GRID = ivec3(32, 18, 16);
const float FIELD_SOFT = 0.3;               // part of a cell where it melts into the next one, point by point (StageField::kMelt)
const int LAMP_SIZE = 8;
const vec2 SHEET = vec2(2048.0, 4096.0);    // width and height of fieldPictures

// A lamp takes eight points:
//   beam   apex, 0 | way, cosine | light, reach | from apex to lens, softness, tangent, shadow | right, gobo | up, blur | air, lens, facets of this lens, distance of usual brightness | -
//   panel  apex, 1 | way, cosine | air, lens, tangent (in mean steps), reach | from apex to lens, columns, rows, shadow | right, u | down, v | tiles 0 to 3 | tiles 4, 5, row, first cell
//   tube   from, -1 / reach² | way, length | its mean light, radius: below 0 when it has a facing | facing, 1: it has one | air, radius, reach, cells | - | tiles 0 to 3 | tiles 4, 5, row, first cell
// A cell: its colour, then the force of the whole panel or tube.
vec4 fieldAt(int i) { return texelFetch(fieldTex, ivec2(i & 1023, i >> 10), 0); }
int lampAt(int lamp) { return int(uField.y) + lamp * LAMP_SIZE; }

/// Light left at a distance from the lens: the same law as every lamp of BBFx.
float fadeOver(float far, float reach) {
    float x = far * far / (reach * reach), edge = clamp(1.0 - x * x, 0.0, 1.0);
    return edge * edge / (1.0 + 12.0 * x);
}

/// A gobo at q, from -1 to 1 across the beam; blur from 0 to 4, a size of tile each.
vec3 goboTile(int which, vec2 q, int level) {
    float size = float(256 >> level);
    int i = which - 1;
    vec2 low = level == 0 ? vec2(float(i & 7) * 256.0, float(i >> 3) * 256.0) : level == 1 ? vec2(float(i & 15) * 128.0, 768.0 + float(i >> 4) * 128.0)
             : vec2(float(i) * size, level == 2 ? 1024.0 : level == 3 ? 1088.0 : 1120.0);
    return textureLod(fieldPictures, (low + clamp((q * 0.5 + 0.5) * size, 0.5, size - 0.5)) / SHEET, 0.0).rgb;
}
vec3 goboAt(int which, vec2 q, float blur) {
    blur = clamp(blur, 0.0, 4.0);
    int level = min(int(blur), 3);
    return mix(goboTile(which, q, level), goboTile(which, q, level + 1), blur - float(level));
}

/// Places on a panel are counted in its mean step. Its own steps, across and down, in that unit: 1 and 1 for a square grid.
vec2 stepsOf(vec3 right, vec3 down) { float x = sqrt(length(down) / length(right)); return vec2(x, 1.0 / x); }
/// Force of a panel or of a tube: its picture has its brightest cell at 1.
float forceOf(vec4 more) { return fieldAt(int(more.w)).w; }

/// The cells of a panel around a point, each a disc of radius `wide`. A panel with every cell at 1 sends 1 all over.
vec3 cellsAround(int first, ivec2 grid, vec2 steps, vec2 at, float wide) {
    ivec2 low = ivec2(floor(at / steps));
    vec3 sum = vec3(0.0);
    for (int k = 0; k < 4; ++k) {
        ivec2 c = low + ivec2(k & 1, k >> 1);
        if (any(lessThan(c, ivec2(0))) || any(greaterThanEqual(c, grid))) continue;
        vec2 off = at - vec2(c) * steps;
        float inside = 1.0 - dot(off, off) / (wide * wide);
        if (inside > 0.0) sum += fieldAt(first + c.y * grid.x + c.x).rgb * sqrt(inside);
    }
    return sum * 1.5 / (PI * wide * wide);
}
/// The same once the discs overlap, before its force: the panel's picture, blurred by 1, 2, 4… 32 steps.
vec3 cellsBlurred(vec4 tiles, vec4 more, vec2 last, vec2 at, float wide) {
    // Past 32 cells of blur, the whole picture grows instead.
    float grown = max(wide / 32.0, 1.0);
    at = last * 0.5 + (at - last * 0.5) / grown;
    wide /= grown;
    float level = clamp(log2(max(wide, 1.0)), 0.0, 5.0);
    int k = min(int(level), 4);
    float s = exp2(float(k) - 1.0);
    vec2 low = clamp(at / s, vec2(-3.0), last / s + 3.0) + 3.5, high = clamp(at * 0.5 / s, vec2(-3.0), last * 0.5 / s + 3.0) + 3.5;
    float xLow = k < 4 ? tiles[k] : more.x, xHigh = k < 3 ? tiles[k + 1] : k == 3 ? more.x : more.y;
    vec3 sum = mix(textureLod(fieldPictures, (vec2(xLow, more.z) + low) / SHEET, 0.0).rgb,
                   textureLod(fieldPictures, (vec2(xHigh, more.z) + high) / SHEET, 0.0).rgb, level - float(k));
    // Nothing past the rim of the outer discs, whatever the coarser blur says.
    vec2 past = at - clamp(at, vec2(0.0), last);
    sum *= 1.0 - smoothstep(0.6, 1.0, length(past) / wide);
    return sum / (grown * grown);
}
vec3 panelPicture(vec4 tiles, vec4 more, ivec2 grid, vec2 steps, vec2 at, float wide) {
    vec3 near = vec3(0.0), blurred = vec3(0.0);
    if (wide < 1.0) near = cellsAround(int(more.w), grid, steps, at, wide);
    if (wide > 0.8) blurred = cellsBlurred(tiles, more, vec2(grid - 1) * steps, at, wide) * forceOf(more);
    return mix(near, blurred, smoothstep(0.8, 1.0, wide));
}
/// Colour of a tube at a place along it, counted in cells, spread over `wide` cells on each side; before its force.
/// Then the same with every cell at 1: the part of that spread the tube fills, for a light that already counts how long it is (tubeOnto).
vec4 tubePicture(vec4 tiles, vec4 more, float cells, float at, float wide) {
    float level = clamp(log2(max(wide, 1.0)), 0.0, 5.0);
    int k = min(int(level), 4);
    float s = exp2(float(k) - 1.0), last = cells - 1.0;
    float low = clamp(at / s, -3.0, last / s + 3.0) + 3.5, high = clamp(at * 0.5 / s, -3.0, last * 0.5 / s + 3.0) + 3.5;
    float xLow = k < 4 ? tiles[k] : more.x, xHigh = k < 3 ? tiles[k + 1] : k == 3 ? more.x : more.y;
    return mix(textureLod(fieldPictures, vec2(xLow + low, more.z + 0.5) / SHEET, 0.0),
               textureLod(fieldPictures, vec2(xHigh + high, more.z + 0.5) / SHEET, 0.0), level - float(k));
}

/// Where the shadow of this fixture starts in the shadow map, and whether a point falls inside it.
vec2 sheetOf(int slot) { return vec2(0.25 * float(slot & 3), 0.5 + 0.25 * float(slot >> 2)); }
bool inSheet(vec2 low, vec3 p) { return all(greaterThan(p.xy, low + 4.0 / 4096.0)) && all(lessThan(p.xy, low + 0.25 - 4.0 / 4096.0)) && p.z < 1.0; }
/// Part of a fixture's light that arrives, by its own shadow map, with soft edges.
float fieldShadow(int slot, vec3 at, float turn) {
    int row = int(uField.w) + slot * 4;
    vec4 p = vec4(at, 1.0);
    p = vec4(dot(fieldAt(row), p), dot(fieldAt(row + 1), p), dot(fieldAt(row + 2), p), dot(fieldAt(row + 3), p));
    if (p.w <= 0.0) return 1.0;
    p.xyz /= p.w;
    if (!inSheet(sheetOf(slot), p.xyz)) return 1.0;
    // The middle and three points on the rim first: when they agree, there is no edge here.
    float sum = 0.0;
    for (int k = 0; k < 8; ++k) {
        if (k == 4 && (sum < 0.001 || sum > 3.999)) return sum * 0.25;
        int i = (8 - k) & 7;
        float r = sqrt((float(i) + 0.5) / 8.0) * 2.5, a = float(i) * 2.39996323 + turn;
        sum += texture(shadowTex, vec3(p.xy + vec2(cos(a), sin(a)) * r / 4096.0, p.z));
    }
    return sum / 8.0;
}
