#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
#include <surface.glsl>
#include <matter.glsl>
uniform sampler2D colorTex;
uniform sampler2D reliefTex;
uniform sampler2D partsTex;             // occlusion, roughness, metal
uniform sampler2D glowTex;
uniform vec4 pictures;                  // which of the four are there
uniform vec4 color;                     // a: opacity
uniform vec4 second;                    // second colour of the matter, w: its strength
uniform vec4 glow;                      // light given off, w: strength
uniform float metal, roughness, relief, occlusion, varnish, film, glass, mirror;
uniform float matter, matterSize;
uniform vec4 tiles;                     // repeats across and up, then the shift
uniform float cutout;                   // drops what is more transparent than this
uniform float edgeFade;                 // floors: distance where they melt into the dark
uniform vec4 laid;                      // pictures: 0 as the model says, 1 projected, 2 wrapped on three sides; then their size
uniform mat4 laidFrom;                  // projected: from the world to the picture
uniform vec4 laidEdge;                  // light along the edges of the picture, w: strength
#ifdef SCULPTED
#include <solids.glsl>
#include <sculpt.glsl>
uniform vec4 gradient;                  // second colour of the shape, w: its strength
uniform float glowing;
in vec4 vClip;
vec3 vPlace, vOwn, vNormal;             // found by walking to the shape
vec2 vUv;
#elif defined(WORLD)
#include <solids.glsl>
#include <world.glsl>
uniform mat4 viewProj, inverseViewProj, fromWorld;
uniform sampler2D reachTex;             // how far the walk can start, one point for sixteen of the picture
uniform vec4 worldTone, worldSecond;    // colour of the whole; second colour, w: its strength
uniform vec4 worldLight, worldRun;      // its lines of light, w: strength; the light that runs, w: where it is
uniform vec4 worldLook;                 // steps of the walk, strength of the light that runs, scene units in a unit, light of the matter
in vec4 vClip;
vec3 vPlace, vOwn, vNormal;
vec2 vUv;
#else
in vec3 vPlace;
in vec3 vOwn;
in vec3 vNormal;
in vec2 vUv;
#endif
#ifdef TINTED
in vec4 vTint;                          // colour of this copy, w: its light
in vec2 vTip;                           // light of its tip, height along the copy
flat in vec2 vCell;                     // its place in the picture
uniform vec4 mosaic;                    // copies across and down, 1: one piece of the picture each, way the model wears it: 1 mirrored, 2 upside down, 4 lying
#endif
#ifdef TEXT
flat in vec2 vBand;                     // from where to where this slice keeps the letters
in float vHigh;
uniform vec4 flatColor;                 // w: 1, this very colour, without any light
#endif
#ifdef THIN
in vec2 vThin;                          // tubes of a truss: part of the point they cover; 1 where they are wide enough to look round
#endif
#if defined(TUNNEL) || defined(WORLD)
#include <old_mist.glsl>
#endif
#ifdef TUNNEL
#include <tunnel.glsl>
#endif
out vec4 fragColor;
vec3 outward;                           // the normal, turned towards whoever looks at this side of the surface

// Relief without tangents, from how the surface and the picture change over a pixel.
mat3 pictureFrame(vec3 n, vec3 p, vec2 uv) {
    vec3 px = dFdx(p), py = dFdy(p);
    vec2 ux = dFdx(uv), uy = dFdy(uv);
    vec3 a = cross(py, n), b = cross(n, px);
    vec3 t = a * ux.x + b * uy.x, s = a * ux.y + b * uy.y;
    float size = inversesqrt(max(max(dot(t, t), dot(s, s)), 1e-12));
    return mat3(t * size, s * size, n);
}
vec3 bumped(vec3 n, vec3 p, float height, float strength) {
    vec3 px = dFdx(p), py = dFdy(p), a = cross(py, n), b = cross(n, px);
    float det = dot(px, a);
    vec3 slope = sign(det) * (dFdx(height) * a + dFdy(height) * b);
    return normalize(abs(det) * n - strength * slope);
}

// One picture seen from the three sides, melted together where the surface turns.
vec4 wrapped(sampler2D tex, vec3 p, vec3 n) {
    vec3 part = pow(abs(n), vec3(4.0));
    part /= part.x + part.y + part.z;
    vec4 sum = texture(tex, vec2(p.x, -p.y) + 0.5) * part.z;
    sum += texture(tex, vec2(p.z * sign(-n.x), -p.y) + 0.5) * part.x;
    return sum + texture(tex, vec2(p.x, p.z) + 0.5) * part.y;
}
vec4 pictureAt(sampler2D tex, vec2 uv) {
    if (laid.x > 1.5) return wrapped(tex, vOwn / max(laid.y, 1e-3) * tiles.x + vec3(tiles.zw, 0.0), outward);
    return texture(tex, uv);
}

#if !defined(SCULPTED) && !defined(WORLD) && !defined(TUNNEL) && !defined(TINTED) && !defined(TEXT)
#define PLAIN
#endif
#ifdef PLAIN
// A room that seems to open behind a flat face: laid.y is its width over its height, laid.z how many times its height it goes back.
float roomShade = 1.0, edgeShine = 0.0;
void shineAt(float away) {
    float wide = max(0.009, 0.75 * fwidth(away));
    edgeShine = max(edgeShine, 1.0 - smoothstep(0.6 * wide, 1.4 * wide, away) + 0.12 * exp(-away * 14.0));
}
vec2 fromSides(vec2 p) { return max(min(p, 1.0 - p), 0.0) * vec2(laid.y, 1.0); }
// Where the look through this point of the face lands. The side walls carry on with the picture, folded over.
vec2 roomBehind(vec2 at, vec3 eye) {
    vec3 way = vec3(at, 0.0) - eye;
    way.z = min(way.z, -1e-4);
    vec2 turned = vec2(way.x < 0.0 ? -1.0 : 1.0, way.y < 0.0 ? -1.0 : 1.0), reach = (step(0.0, turned) - at) * turned / max(abs(way.xy), 1e-6);
    float back = -laid.z / way.z, t = min(back, min(reach.x, reach.y));
    vec3 hit = vec3(at, 0.0) + way * t;
    vec2 side = fromSides(hit.xy);
    float near = max(hit.z + laid.z, 0.0);                  // from the far wall towards us
    if (t == back) { if (laidEdge.w > 0.0) shineAt(min(side.x, side.y)); return hit.xy; }
    bool across = reach.x < reach.y;
    roomShade = (across ? 0.6 : turned.y > 0.0 ? 0.75 : 0.45) * mix(1.0, 0.45, clamp(near / laid.z, 0.0, 1.0));
    if (laidEdge.w > 0.0) shineAt(min(near, across ? side.y : side.x));
    float folded = near / (across ? laid.y : 1.0);
    if (across) return vec2(turned.x > 0.0 ? 1.0 - folded : folded, hit.y);
    return vec2(hit.x, turned.y > 0.0 ? 1.0 - folded : folded);
}
#endif

void main() {
#ifdef SCULPTED
    vec3 from, way;
    float enter, leave, t, trap, unused;
    if (!pathInBox(vClip, from, way, enter, leave)) discard;
    if (!walk(from, way, enter, leave, int(sculptMore.x), 0.6 * uScreen.w, t, trap)) discard;
    vec3 here = from + way * t;
    vPlace = (world * vec4(here, 1.0)).xyz;
    vec4 seenAt = viewProj * vec4(vPlace, 1.0);
    gl_FragDepth = clamp(seenAt.z / seenAt.w * 0.5 + 0.5, 0.0, 1.0);
    vec2 e = vec2(1.0, -1.0) * max(0.0007, t * uScreen.w * 0.5);
    vec3 slope = e.xyy * shapeAt(here + e.xyy, unused) + e.yyx * shapeAt(here + e.yyx, unused)
               + e.yxy * shapeAt(here + e.yxy, unused) + e.xxx * shapeAt(here + e.xxx, unused);
    vec3 ownNormal = normalize(slope + vec3(1e-9, 0.0, 0.0));
    vNormal = normalize(mat3(world) * ownNormal);
    // Hollows are darker: how much closer the shape is than it would be over open ground.
    float open = 1.0;
    for (int i = 1; i <= 4; ++i) {
        float reach = 0.012 * float(i * i);
        open -= max(reach - shapeAt(here + ownNormal * reach, unused), 0.0) / reach * 0.24;
    }
    vUv = vec2(here.x, -here.y) + 0.5;
    vOwn = here * length(world[0].xyz);     // matters keep their grain whatever the size
    outward = vNormal;
#elif defined(WORLD)
    vec4 near4 = inverseViewProj * vec4(vClip.xy / vClip.w, -1.0, 1.0), far4 = inverseViewProj * vec4(vClip.xy / vClip.w, 1.0, 1.0);
    vec3 from = (intoWorld * vec4(near4.xyz / near4.w, 1.0)).xyz, way = normalize(mat3(intoWorld) * (far4.xyz * near4.w - near4.xyz * far4.w) * sign(near4.w));
    float t = texelFetch(reachTex, ivec2(gl_FragCoord.xy) / 4, 0).r;
    if (t >= worldMore.x || !walk(from, way, int(worldLook.x * 2.5), 0.6 * uScreen.w, t)) discard;
    vec3 here = from + way * t, turned_[4] = vec3[4](vec3(1.0, -1.0, -1.0), vec3(-1.0, -1.0, 1.0), vec3(-1.0, 1.0, -1.0), vec3(1.0));
    worldAt(here);
    vec4 dressed = skin;
    coloured = false;
    vPlace = (fromWorld * vec4(here, 1.0)).xyz;
    vec4 seenAt = viewProj * vec4(vPlace, 1.0);
    gl_FragDepth = clamp(seenAt.z / seenAt.w * 0.5 + 0.5, 0.0, 1.0);
    float apart = max(0.0012, t * uScreen.w * 0.7);
    vec3 slope = vec3(1e-9, 0.0, 0.0);
    for (int i = 0; i < 4; ++i) slope += turned_[i] * worldAt(here + turned_[i] * apart);
    vec3 ownNormal = normalize(slope);
    // A ray that brushes past an edge meets the side that nobody sees: lit as such, it would draw a row of dark dots there.
    float brushed = dot(ownNormal, way) + 0.06;
    if (brushed > 0.0) ownNormal = normalize(ownNormal - way * brushed * 25.0);
    vNormal = normalize(mat3(fromWorld) * ownNormal);
    // Hollows are darker: how much closer the walls are than they would be over open ground.
    float open = 1.0;
    for (int i = 1; i <= 3; ++i) {
        float reach = 0.07 * float(i * i);
        open -= max(reach - worldAt(here + ownNormal * reach) / worldMore.w, 0.0) / reach * 0.3;
    }
    vOwn = vec3(here.xy - wayAt(here.z), abs(mod(worldPlace.w + here.z, 512.0) - 256.0)) * worldLook.z;
    outward = vNormal;
    vec3 facing_ = abs(ownNormal);
    vUv = (facing_.y > max(facing_.x, facing_.z) ? vOwn.xz : facing_.x > facing_.z ? vOwn.zy : vOwn.xy) / max(laid.y, 1e-3);
#else
    // Seen from behind, or on a model whose normals point inwards (several from 2006), the normal is turned over.
    // A smooth normal may lean a little past the edge of a shape: the surface itself decides, not the angle.
    vec3 towards = uEye.xyz - vPlace, flatOne = cross(dFdx(vPlace), dFdy(vPlace));
    flatOne *= sign(dot(flatOne, towards));
    outward = normalize(vNormal);
    if (dot(outward, towards) < 0.0 && dot(outward, flatOne) < 0.0) outward = -outward;
#endif
#ifdef TUNNEL
    if (opened() || missing()) discard;
    Wall wall = wallHere();
#endif
    vec2 uv = vUv * tiles.xy + tiles.zw;
    if (laid.x > 0.5 && laid.x < 1.5) {
        vec4 p = laidFrom * vec4(vPlace, 1.0);
        uv = p.xy / p.w;
#ifdef PLAIN
        if (laid.z > 0.0) uv = roomBehind(uv, (laidFrom * vec4(uEye.xyz, 1.0)).xyz);
#endif
        uv = uv * tiles.xy + tiles.zw;
    }
#ifdef PLAIN
    if (laidEdge.w > 0.0) { vec2 side = fromSides((laidFrom * vec4(vPlace, 1.0)).xy); shineAt(min(side.x, side.y)); }
#endif
#ifdef TINTED
    if (mosaic.z > 0.5) {
        vec2 piece = fract(vUv);
        int turn = int(mosaic.w + 0.5);
        if (turn >= 4) piece = piece.yx;
        if ((turn & 1) == 1) piece.x = 1.0 - piece.x;
        if ((turn & 2) == 2) piece.y = 1.0 - piece.y;
        uv = (vCell * (mosaic.xy - 1.0) + piece) / mosaic.xy * tiles.xy + tiles.zw;
    }
#endif
    vec4 base = color;
    base.rgb = toLinear(base.rgb);
    if (pictures.x > 0.0) { vec4 c = pictureAt(colorTex, uv); base *= vec4(toLinear(c.rgb), c.a); }
#ifdef TINTED
    base.rgb *= toLinear(vTint.rgb);
#endif
#ifdef TEXT
    if (vHigh < vBand.x || vHigh > vBand.y) discard;
    if (flatColor.w > 0.5) {
        fragColor = vec4(pictures.x > 0.0 ? toScreen(base.rgb) : flatColor.rgb, base.a);
        return;
    }
#endif
#ifdef SCULPTED
    base.rgb = mix(base.rgb, toLinear(gradient.rgb), clamp(trap, 0.0, 1.0) * gradient.w);
#endif
#ifdef WORLD
    base.rgb *= mix(toLinear(worldTone.rgb), toLinear(worldSecond.rgb), clamp(dressed.x, 0.0, 1.0) * worldSecond.w);
#endif
    if (base.a < cutout) discard;
#ifdef TUNNEL
    vec3 smooth3 = outward, paint = toLinear(wall.picture.rgb);
    float screen = layingMore.z, covered = wall.covered;
    base.a *= mix(1.0, wall.picture.a, covered);
    if (covered > 0.5 && wall.picture.a < 0.004) discard;
#endif

    Surface s;
    s.at = vPlace;
    s.view = normalize(uEye.xyz - vPlace);
    vec3 n = outward;
    s.metal = metal; s.rough = roughness; s.hidden = 1.0;
#ifdef THIN
    base.a *= vThin.x;
    s.rough = mix(1.0, s.rough, vThin.y);                  // seen in one point, a tube shows all its sides at once: no spark
#endif
    if (pictures.z > 0.0) { vec3 c = texture(partsTex, uv).rgb; s.hidden = mix(1.0, c.r, occlusion); s.rough *= c.g; s.metal *= c.b; }
    if (pictures.y > 0.0) {
        vec3 r = texture(reliefTex, uv).xyz * 2.0 - 1.0;      // green goes up the picture, as in glTF
        n = normalize(pictureFrame(n, vPlace, uv) * vec3(r.x * relief, -r.y * relief, r.z));
    }
#if defined(SCULPTED) || defined(WORLD)
    s.hidden = clamp(open, 0.05, 1.0);
#endif
    s.glow = toLinear(glow.rgb) * glow.w;
    if (pictures.w > 0.0) {
        vec4 c = pictureAt(glowTex, uv);
        s.glow *= toLinear(c.rgb);
        base.a *= c.a;                                     // a screen whose picture has holes has holes too
        if (c.a < 0.004) discard;
    }
#ifdef TINTED
    float shining = vTint.w + vTip.x * pow(vTip.y, 6.0);
    if (glow.w > 0.0) s.glow *= shining * (pictures.w > 0.0 ? vec3(1.0) : toLinear(vTint.rgb));
    else s.glow = toLinear(vTint.rgb) * max(shining - 1.0, 0.0);       // a matter without light of its own can be lit up too
#endif
#ifdef SCULPTED
    float deep = clamp(trap, 0.0, 1.0) * gradient.w;
    if (glow.w > 0.0) s.glow *= glowing * mix(vec3(1.0), toLinear(gradient.rgb) * 1.5, deep);
    else s.glow = toLinear(gradient.rgb) * deep * max(glowing - 1.0, 0.0);
#endif
#ifdef PLAIN
    base.rgb *= roomShade;
    s.glow = s.glow * roomShade + toLinear(laidEdge.rgb) * laidEdge.w * edgeShine;
#endif
    if (matter > 0.5) {
        vec3 own = vOwn / max(matterSize, 1e-3);
#ifdef TINTED
        if (matter > 12.5 && matter < 13.5) own += floor(hash33(vec3(vCell * 91.0, 5.0)) * 400.0);      // no two buildings alike
#endif
        Matter m = matterAt(int(matter + 0.5), own, outward);
        bool rust = matter > 13.5 && matter < 14.5;      // eaten away, it is no longer metal, and its brown varies
        base.rgb = mix(base.rgb * m.tone, toLinear(second.rgb) * (rust ? m.tone : 1.0), m.alt * second.w);
        if (rust) s.metal *= 1.0 - m.alt;
        s.rough = clamp(s.rough + m.rough, 0.03, 1.0);
        n = bumped(n, vPlace, m.height * matterSize, relief);
        if (matter > 7.5 && matter < 9.5 || matter > 10.5 && matter < 11.5 || matter > 12.5 && matter < 13.5) s.glow *= m.glow;
    }
#ifdef TUNNEL
    // A picture covers the matter; the joints show it.
    n = normalize(mix(n, smooth3, covered));
    base.rgb = mix(base.rgb, screen > 0.0 ? vec3(0.004) : paint, covered);
    float heard = mix(1.0, wall.note * wall.note * 2.2, slabsMore.y);
    s.glow *= runPlace.w;
    s.glow = mix(s.glow * heard, paint * (screen > 0.0 ? screen * heard : wall.note * wall.note * 2.0 * slabsMore.y), covered);
    if (laying.w < 0.5) s.glow += base.rgb * wall.note * wall.note * 2.0 * slabsMore.y * (1.0 - wall.joint);
    s.glow += toLinear(jointLight.rgb) * jointLight.w * wall.joint;
    float away = (vWall.z - runPlace.x) / 1.2;
    s.glow += toLinear(runLight.rgb) * runLight.w * exp(-away * away) * (0.25 + 0.75 * max(wall.joint, luma(mix(vec3(0.5), paint, covered))));
#endif
#ifdef WORLD
    // Its lines of light, each at the note of its place, and the light that runs away on a hit.
    float note = soundBand(dressed.y), running = (here.z - worldRun.w) / 1.6;
    s.glow = s.glow * worldLook.w + toLinear(worldLight.rgb) * worldLight.w * clamp(dressed.z, 0.0, 1.0) * mix(1.0, note * note * 2.5, min(worldMore.y, 1.0));
    s.glow += toLinear(worldRun.rgb) * worldLook.y * exp(-running * running) * (0.12 + dressed.z);
    base.a *= 1.0 - smoothstep(0.55, 0.97, t / worldMore.x);
#endif
    s.normal = n;
    s.color = base.rgb;
    s.varnish = varnish; s.film = film; s.clear = glass; s.mirror = mirror;
    vec3 result = lit(s, gl_FragCoord.xy);
    float solid = base.a;
    if (edgeFade > 0.0) solid *= 1.0 - smoothstep(edgeFade * 0.35, edgeFade, length(vPlace.xz - uEye.xz * 0.5));
    fragColor = vec4(mix(uAir.rgb, toScreen(result), seenThrough(vPlace)), solid);
#if defined(TUNNEL) || defined(WORLD)
    fragColor.rgb = mix(mistColor.rgb, fragColor.rgb, seenInMist(length(vPlace - uEye.xyz)));
#endif
}
