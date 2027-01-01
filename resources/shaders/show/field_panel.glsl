// A panel met by a look: common to its two passes.
flat in int vLamp;
out vec4 fragColor;
struct Panel { vec3 way; float air, lens, tangent, reach; ivec2 grid; int slot; vec4 tiles, more; vec2 steps, last, a, g; float z, gz; };
/// Along the ray: a + g t is the place in mean steps, from 0 to `last`, z + gz t the distance from the face.
Panel panelHere(Ray ray) {
    vec4 place = fieldAt(vLamp), path = fieldAt(vLamp + 1), third = fieldAt(vLamp + 2), more = fieldAt(vLamp + 3), right = fieldAt(vLamp + 4), down = fieldAt(vLamp + 5);
    Panel p;
    p.way = path.xyz;
    p.air = third.x; p.lens = third.y; p.tangent = third.z; p.reach = third.w;
    p.grid = ivec2(more.yz);
    p.slot = int(more.w);
    p.tiles = fieldAt(vLamp + 6);
    p.more = fieldAt(vLamp + 7);
    p.steps = stepsOf(right.xyz, down.xyz);
    p.last = vec2(p.grid - 1) * p.steps;
    p.a = vec2(dot(ray.from, right.xyz) + right.w, dot(ray.from, down.xyz) + down.w) * p.steps;
    p.g = vec2(dot(ray.way, right.xyz), dot(ray.way, down.xyz)) * p.steps;
    p.z = dot(ray.from - place.xyz, path.xyz) - more.x;
    p.gz = dot(ray.way, path.xyz);
    return p;
}
/// Keeps the part of the ray inside the lit room, up to `reach`.
void keepInside(Panel p, float reach, inout Ray ray) {
    keepAbove(p.z, p.gz, ray.start, ray.end);
    keepAbove(reach - p.z, -p.gz, ray.start, ray.end);
    float wide = p.lens + p.tangent * p.z, grows = p.tangent * p.gz;
    keepAbove(p.a.x + wide, p.g.x + grows, ray.start, ray.end);
    keepAbove(p.last.x - p.a.x + wide, grows - p.g.x, ray.start, ray.end);
    keepAbove(p.a.y + wide, p.g.y + grows, ray.start, ray.end);
    keepAbove(p.last.y - p.a.y + wide, grows - p.g.y, ray.start, ray.end);
}
/// Radius of a small beam in mean steps, never thinner than what a pixel sees.
float beamAt(Panel p, float z, float t) {
    float wide = p.lens + p.tangent * max(z, 0.0), pixel = uFieldMore.z * t * length(p.g) * 0.7;
    return sqrt(wide * wide + pixel * pixel);
}
/// Where the small beams are told apart: 1, then 0 once they melt together.
float apart(float wide) { return 1.0 - smoothstep(0.72, 1.0, wide); }
float panelFade(Panel p, float z) { float x = z / p.reach, edge = clamp(1.0 - x * x * x * x, 0.0, 1.0); return edge * edge; }
/// The most it can add to the picture along this look, with every cell lit.
float shownBy(Panel p, Ray ray) {
    float nearest = max(min(p.z + p.gz * ray.start, p.z + p.gz * ray.end), 0.0);
    return p.air * phaseOf(-dot(ray.way, p.way)) * AIR * uAirMore.y * (ray.end - ray.start) * panelFade(p, nearest);
}
