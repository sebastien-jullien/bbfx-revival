// What the air shows of the fixtures: common to beams, panels and tubes. Follows show_common, scene and field.
uniform sampler2D depthTex;             // half size: the nearest and the farthest depth under each point (field_split.frag)
uniform float nearest;                  // 1: the light up to the nearest, 0: up to the farthest
uniform sampler3D dustTex;
uniform vec4 drawn;                     // width and height of what is drawn into, then 1 over them
uniform float floorAt;                  // in the picture seen in a floor: nothing shows below it

struct Ray { vec3 from, way; float start, end; };
/// The look through this point, up to the solid thing at this depth.
Ray rayTo(float depth) {
    vec4 p = uInvViewProj * vec4(gl_FragCoord.xy * drawn.zw * 2.0 - 1.0, min(depth, 0.99999) * 2.0 - 1.0, 1.0);
    Ray ray;
    ray.from = uEye.xyz;
    // Without dividing first: in the picture seen in a floor, the far end may lie past infinity.
    ray.way = p.xyz - uEye.xyz * p.w;
    float far = length(ray.way);
    ray.way /= far;
    ray.start = 0.0;
    ray.end = depth >= 1.0 ? 1.0e5 : far / max(p.w, 1e-12);
    if (floorAt > -1.0e5 && ray.from.y < floorAt) ray.start = ray.way.y > 1e-5 ? (floorAt - ray.from.y) / ray.way.y : 1.0e6;
    return ray;
}
Ray rayHere() { vec2 two = texelFetch(depthTex, ivec2(gl_FragCoord.xy), 0).rg; return rayTo(nearest > 0.5 ? two.x : two.y); }
/// Keeps the part of a ray where a + b t is above 0.
void keepAbove(float a, float b, inout float start, inout float end) {
    if (abs(b) < 1e-9) { if (a < 0.0) end = start - 1.0; return; }
    if (b > 0.0) start = max(start, -a / b); else end = min(end, -a / b);
}
/// A look as the shadow map of a lamp sees it: worked out once, then one reading a point. Slot -1: no shadow.
/// `shown`: the most that this light can add to the picture here; too weak for its shadow to be told, it is not read.
struct Veil { vec4 from, way; vec2 low; bool here; float part; };
Veil veilOf(int slot, Ray ray, float shown) {
    Veil veil;
    veil.part = slot >= 0 ? smoothstep(0.006, 0.012, shown) : 0.0;
    veil.here = veil.part > 0.0;
    if (!veil.here) return veil;
    int row = int(uField.w) + slot * 4;
    vec4 a = fieldAt(row), b = fieldAt(row + 1), c = fieldAt(row + 2), d = fieldAt(row + 3), from = vec4(ray.from, 1.0);
    veil.from = vec4(dot(a, from), dot(b, from), dot(c, from), dot(d, from));
    veil.way = vec4(dot(a.xyz, ray.way), dot(b.xyz, ray.way), dot(c.xyz, ray.way), dot(d.xyz, ray.way));
    veil.low = sheetOf(slot);
    return veil;
}
float throughVeil(Veil veil, float t) {
    vec4 p = veil.from + veil.way * t;
    return p.w > 0.0 && inSheet(veil.low, p.xyz / p.w) ? mix(1.0, texture(shadowTex, p.xyz / p.w), veil.part) : 1.0;
}
/// Dust that drifts: around 1, never regular.
float dustAt(vec3 q) {
    float t = uTime.x;
    float large = texture(dustTex, q * 0.0045 + t * vec3(0.0025, -0.0055, 0.002)).r;
    float fine = texture(dustTex, q * 0.021 + t * vec3(-0.004, -0.013, 0.006)).r;
    return 0.42 + 0.72 * large + 0.44 * fine;
}
/// The same in half the work, for a walk of several steps: the large on one, the fine on the next.
float dustAt(vec3 q, int i) {
    float t = uTime.x;
    return (i & 1) == 0 ? 0.28 + 1.44 * texture(dustTex, q * 0.0045 + t * vec3(0.0025, -0.0055, 0.002)).r
                        : 0.56 + 0.88 * texture(dustTex, q * 0.021 + t * vec3(-0.004, -0.013, 0.006)).r;
}
/// The air sends more light onward than back: a beam coming at us is brighter than one going away.
float phaseOf(float towards) { float x = 0.5 + 0.5 * towards; return 0.34 + 0.75 * x * x * x + 1.5 * pow(x, 14.0); }
float throughMist(float far) { return exp(-mistBefore(far)); }
const float AIR = 0.004;                // the same visibility as the beams of the other lamps
