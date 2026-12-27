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
#ifdef SCULPTED
#include <sculpt.glsl>
uniform vec4 gradient;                  // second colour of the shape, w: its strength
uniform float glowing;
in vec4 vClip;
vec3 vPlace, vOwn, vNormal;             // found by walking to the shape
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
uniform vec4 mosaic;                    // copies across and down, 1: one piece of the picture each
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
#else
    // Seen from behind, or on a model whose normals point inwards (several from 2006), the normal is turned over.
    // A smooth normal may lean a little past the edge of a shape: the surface itself decides, not the angle.
    vec3 towards = uEye.xyz - vPlace, flatOne = cross(dFdx(vPlace), dFdy(vPlace));
    flatOne *= sign(dot(flatOne, towards));
    outward = normalize(vNormal);
    if (dot(outward, towards) < 0.0 && dot(outward, flatOne) < 0.0) outward = -outward;
#endif
    vec2 uv = vUv * tiles.xy + tiles.zw;
    if (laid.x > 0.5 && laid.x < 1.5) {
        vec4 p = laidFrom * vec4(vPlace, 1.0);
        uv = p.xy / p.w * tiles.xy + tiles.zw;
    }
#ifdef TINTED
    if (mosaic.z > 0.5) uv = (vCell * (mosaic.xy - 1.0) + fract(vUv)) / mosaic.xy * tiles.xy + tiles.zw;
#endif
    vec4 base = color;
    base.rgb = toLinear(base.rgb);
    if (pictures.x > 0.0) { vec4 c = pictureAt(colorTex, uv); base *= vec4(toLinear(c.rgb), c.a); }
#ifdef TINTED
    base.rgb *= toLinear(vTint.rgb);
#endif
#ifdef SCULPTED
    base.rgb = mix(base.rgb, toLinear(gradient.rgb), clamp(trap, 0.0, 1.0) * gradient.w);
#endif
    if (base.a < cutout) discard;

    Surface s;
    s.at = vPlace;
    s.view = normalize(uEye.xyz - vPlace);
    vec3 n = outward;
    s.metal = metal; s.rough = roughness; s.hidden = 1.0;
    if (pictures.z > 0.0) { vec3 c = texture(partsTex, uv).rgb; s.hidden = mix(1.0, c.r, occlusion); s.rough *= c.g; s.metal *= c.b; }
    if (pictures.y > 0.0) {
        vec3 r = texture(reliefTex, uv).xyz * 2.0 - 1.0;      // green goes up the picture, as in glTF
        n = normalize(pictureFrame(n, vPlace, uv) * vec3(r.x * relief, -r.y * relief, r.z));
    }
#ifdef SCULPTED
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
    s.normal = n;
    s.color = base.rgb;
    s.varnish = varnish; s.film = film; s.clear = glass; s.mirror = mirror;
    vec3 result = lit(s, gl_FragCoord.xy);
    float solid = base.a;
    if (edgeFade > 0.0) solid *= 1.0 - smoothstep(edgeFade * 0.35, edgeFade, length(vPlace.xz - uEye.xz * 0.5));
    fragColor = vec4(mix(uAir.rgb, toScreen(result), seenThrough(vPlace)), solid);
}
