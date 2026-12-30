// The wall of a tunnel: where it opens on another way, its slabs, the pictures laid on it.
in vec3 vWall;                  // share of the way around, pictures along, rings along
in vec4 vCross;                 // place in the plane of the ring, distance of the other way, size
in vec2 vSpin;                  // turn of the section
uniform vec4 sections;          // first and second section, passage, middle of the right-hand wall
uniform vec4 slabs;             // 0 none, 1 a piece each, 2 the whole picture, 3 its own; around, along a ring, joint
uniform vec4 slabsMore;         // share missing, strength of their notes, 0 around 1 away 2 chance, chance
const float CYCLE = 1200.0;     // rings and pictures are counted up to here, then again

// Distance of the wall in each direction: the same as in TunnelNode.cpp.
float sectionRadius(int which, float a) {
    float c = abs(cos(a)), s = abs(sin(a));
    if (which == 1) return 0.886 / max(c, s);
    if (which == 2) return 0.952 / cos(mod(a + PI / 6.0, PI / 3.0) - PI / 6.0);
    if (which == 3) {
        float fifth = 0.4 * PI, x = mod(a - 0.5 * PI, fifth), to = min(x, fifth - x);
        return 1.35 * 0.7 * sin(0.5 * fifth) / (1.35 * sin(to) + 0.7 * sin(0.5 * fifth - to));
    }
    if (which == 4) return 1.0 / max(c / 1.6, s / 0.8);
    if (which == 5) return 1.0 / max(c / 0.5, s / 1.5);
    return 1.0;
}
/// Is this point of the wall inside the other way? There the two ways are one.
bool opened() {
    if (vCross.z == 0.0) return false;
    vec2 p = vec2(vCross.x + vCross.z, vCross.y);
    vec2 spin = normalize(vSpin);
    p = vec2(dot(p, spin), dot(p, vec2(-spin.y, spin.x))) / vCross.w;
    float a = atan(p.y, p.x), far = length(p) / mix(sectionRadius(int(sections.x + 0.5), a), sectionRadius(int(sections.y + 0.5), a), sections.z);
    // Two flat floors lie in the same plane: each is drawn on its own side only. One goes a hair beyond: no point is left out.
    return far < 0.997 || far < 1.003 && abs(vCross.x) > abs(vCross.x + vCross.z) + (vCross.z > 0.0 ? 0.006 * vCross.w : 0.0);
}
/// What is left of a whole number: mod(3.0, 3.0) gives 3.0 on some cards.
float rest(float whole, float n) { return whole - n * floor((whole + 0.5) / n); }
float cellChance(vec2 cell, float more) { return hash13(vec3(rest(cell.x, CYCLE) + 0.5, rest(cell.y, CYCLE) + 0.5, more)); }
vec2 slabPlace() { return vec2(vWall.x * slabs.y, vWall.z * slabs.z); }
vec2 slabCell(vec2 at) { return vec2(rest(floor(at.x), slabs.y), floor(at.y)); }
bool missing() { return slabs.x > 0.5 && slabsMore.x > 0.0 && cellChance(slabCell(slabPlace()), slabsMore.w) < slabsMore.x; }

#ifdef TUNNEL
uniform sampler2D wallA, wallB, wallC, wallD, pastTex;
uniform vec4 laying;            // pictures around, 1: upright on the sides, 1: every other one turned over, how many pictures
uniform vec4 layingMore;        // 0 by ring, 1 by wall, 2 by chance; slide around, light of the picture, chance
uniform vec4 pictureShapes;     // width over height of each
uniform vec4 tileSize;          // a picture: around, along; a slab: around, along
uniform vec4 jointLight;        // colour, strength
uniform vec4 runLight;          // colour, strength
uniform vec4 runPlace;          // ring reached by the light that runs, ring of the eye, rings seen, light of the matter
uniform vec4 past;              // newest of the kept pictures, how many older from a ring to the next, their table

uniform vec4 darkTone, lightTone;       // the two colours a picture can take; strength
/// The picture in two colours: black stays black, half light has the first one, full light the second one.
vec3 twoColours(vec3 tone) {
    float light = max(tone.r, max(tone.g, tone.b)) * 0.6 + luma(tone) * 0.4;
    vec3 two = light < 0.5 ? darkTone.rgb * light * 2.0 : mix(darkTone.rgb, lightTone.rgb, light * 2.0 - 1.0);
    return mix(tone, two, darkTone.w);
}

struct Wall { vec4 picture; float covered, joint, note; };

/// Turns a tile of the wall into a place in a picture, first row on top.
vec2 facing(vec2 local, float around) {
    if (laying.y < 0.5) return vec2(local.x, 1.0 - local.y);
    bool left = abs(fract(around - sections.w + 0.5) - 0.5) > 0.25;
    return left ? vec2(local.y, local.x) : vec2(1.0 - local.y, 1.0 - local.x);
}
vec4 pictureNumber(int which, vec2 uv, vec2 dx, vec2 dy) {
    if (which == 0) {
        if (past.y == 0.0) return textureGrad(wallA, uv, dx, dy);
        // Each ring shows the picture of another moment.
        float ring = floor(vWall.z) + 0.5 - runPlace.y;
        float age = clamp(past.y > 0.0 ? ring * past.y : (ring - runPlace.z) * past.y, 0.0, past.z * past.w - 2.0);
        float slot = mod(past.x - floor(age), past.z * past.w);
        vec2 half1 = 0.5 / vec2(textureSize(pastTex, 0)) * past.zw;
        return textureLod(pastTex, (vec2(mod(slot, past.z), floor(slot / past.z)) + clamp(uv, half1, 1.0 - half1)) / past.zw, 0.0);
    }
    if (which == 1) return textureGrad(wallB, uv, dx, dy);
    if (which == 2) return textureGrad(wallC, uv, dx, dy);
    return textureGrad(wallD, uv, dx, dy);
}
vec2 pictureSize(int which) {
    return vec2(which == 0 ? textureSize(wallA, 0) : which == 1 ? textureSize(wallB, 0) : which == 2 ? textureSize(wallC, 0) : textureSize(wallD, 0));
}
int chosenPicture(vec2 cell, float order) {
    float n = laying.w;
    if (order < 0.5) return int(rest(cell.y, n) + 0.5);
    if (order < 1.5) return int(rest(cell.x, n) + 0.5);
    return min(int(cellChance(cell, layingMore.w + 17.0) * n), int(n) - 1);
}

/// Sound of a slab: the loudest of its share of the notes.
float slabNote(float order, float share) {
    float most = 0.0;
    for (int i = -2; i <= 2; ++i) most = max(most, soundBand(order + share * float(i) * 0.2));
    return most;
}

Wall wallHere() {
    Wall w;
    w.picture = vec4(0.0); w.covered = 0.0; w.joint = 0.0; w.note = 0.0;
    vec2 place = slabPlace(), cell = slabCell(place), local = fract(place);
    if (slabs.x > 0.5) {
        // The joint keeps the same width on every side of a slab.
        vec2 edge = (0.5 - abs(local - 0.5)) * tileSize.zw;
        float wide = 0.25 * slabs.w * min(tileSize.z, tileSize.w), here = min(edge.x, edge.y), soft = max(fwidth(vWall.x) * slabs.y * tileSize.z, fwidth(vWall.z) * slabs.z * tileSize.w);
        w.joint = slabs.w > 0.0 ? 1.0 - smoothstep(wide - soft * 0.5, wide + soft * 0.5, here) : 0.0;
        float order = slabsMore.z < 0.5 ? (cell.x + 0.5) / slabs.y : slabsMore.z < 1.5 ? clamp((floor(vWall.z) - runPlace.y) / runPlace.z, 0.0, 1.0) : cellChance(cell, slabsMore.w + 5.0);
        w.note = slabNote(order, slabsMore.z < 0.5 ? 1.0 / slabs.y : slabsMore.z < 1.5 ? 1.0 / runPlace.z : 0.05);
    }
    if (laying.w < 0.5) return w;
    vec2 tile = vec2(vWall.x * laying.x + layingMore.y, vWall.y);
    vec2 dx = dFdx(tile), dy = dFdy(tile), own = floor(tile), inside = tile - own;
    int which = chosenPicture(vec2(rest(own.x, laying.x), own.y), layingMore.x);
    float around = (own.x + 0.5 - layingMore.y) / laying.x;
    vec2 uv;
    if (slabs.x > 1.5) {
        which = chosenPicture(cell, slabs.x > 2.5 ? 2.0 : layingMore.x);
        inside = local;
        around = (cell.x + 0.5) / slabs.y;
        dx = dFdx(place); dy = dFdy(place);
        own = floor(place);
    }
    if (laying.z > 0.5) inside = mix(inside, 1.0 - inside, vec2(rest(own.x, 2.0), rest(own.y, 2.0)));
    uv = facing(inside, around);
    if (slabs.x > 1.5) {
        // The whole picture fills the slab: what does not fit is cut, nothing is stretched.
        float slab = laying.y < 0.5 ? tileSize.z / tileSize.w : tileSize.w / tileSize.z, ratio = pictureShapes[which] / slab;
        uv = (uv - 0.5) * vec2(min(1.0 / ratio, 1.0), min(ratio, 1.0)) + 0.5;
    }
    if (laying.y > 0.5) { dx = dx.yx; dy = dy.yx; }
    // Turned over or cut, a picture does not go on into the next one: its edge stays its own.
    if (laying.z > 0.5 || slabs.x > 1.5) {
        vec2 half1 = 0.5 / pictureSize(which);
        uv = clamp(uv, half1, 1.0 - half1);
    }
    w.picture = pictureNumber(which, uv, dx, dy);
    if (darkTone.w > 0.0) w.picture.rgb = twoColours(w.picture.rgb);
    w.covered = (1.0 - w.joint);
    return w;
}
#endif
