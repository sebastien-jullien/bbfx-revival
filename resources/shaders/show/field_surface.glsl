// The light of the fixtures on a surface. Follows show_common, scene, field and what surface.glsl knows of a matter.
// Everything known of the surface, whichever lamp lights it.
struct Struck { float nv, a, coat; vec3 base, body; };
/// What a surface sends back of a light coming from `l`; `wide` softens the highlight of a large source.
vec3 sentBack(Surface s, Struck k, vec3 l, float wide) {
    float nl = dot(s.normal, l);
    if (nl <= 0.0) return vec3(0.0);
    float a = clamp(k.a + wide, 0.0, 1.0), narrower = k.a / a;
    vec3 h = normalize(l + s.view);
    float nh = clamp(dot(s.normal, h), 0.0, 1.0), vh = clamp(dot(s.view, h), 0.0, 1.0);
    vec3 fresnel = k.base + (1.0 - k.base) * pow(1.0 - vh, 5.0);
    vec3 one = (k.body * (1.0 - fresnel) / PI + fresnel * min(ggx(nh, a) * seen(nl, k.nv, a) * narrower * narrower, 60.0)) * nl;
    if (s.varnish > 0.0) one = one * (1.0 - k.coat) + s.varnish * min(ggx(nh, 0.01 + wide) * seen(nl, k.nv, 0.01), 60.0) * (0.04 + 0.96 * pow(1.0 - vh, 5.0)) * nl;
    return one * PI;
}

/// Light of a round tube on a flat surface: exact, whatever the distance. Along its line, the tube goes from l1 to l1 + size, counted from
/// the point's nearest place; there, the line is `high` above the surface and d2 away, squared; it rises by `rise`. near2: to the tube itself.
/// Past twice its length, two points of the tube say as much, to a thousandth.
float tubeOnto(float l1, float size, float high, float rise, float d2, float near2) {
    float l2 = l1 + size, first = high + l1 * rise, last = high + l2 * rise;
    if (first <= 0.0 && last <= 0.0) return 0.0;
    if (near2 > size * size * 4.0 && min(first, last) > 0.0) {
        const vec2 PLACES = vec2(0.2113249, 0.7886751);
        vec2 l = l1 + size * PLACES, r2 = d2 + l * l, r4 = r2 * r2;
        return 0.5 * size * sqrt(d2) * dot(mix(vec2(first), vec2(last), PLACES), r4.yx) / (r4.x * r4.y);
    }
    // Only what is above the surface.
    if (first < 0.0) l1 = -high / rise;
    else if (last < 0.0) l2 = -high / rise;
    float d = sqrt(d2), far1 = 1.0 / (d2 + l1 * l1), far2 = 1.0 / (d2 + l2 * l2);
    // The angle the tube fills, seen from the point, in one go.
    float fills = l2 * far2 - l1 * far1 + atan((l2 - l1) * d, d2 + l1 * l2) / d;
    return max(0.5 * (fills * high / d + d * (far1 - far2) * rise), 0.0);
}

/// Which cell of the view a point is in: a column of the picture, a shell around the eye. Near a border, one point in two takes the next
/// cell: two cells do not keep the same lamps of a crowd, and a sharp change would draw a line on the floor. turn: a chance of this point.
int cellOf(vec3 at, float turn) {
    vec3 soft = (fract(turn * vec3(0.15915494, 1.1141, 2.7057)) - 0.5) * FIELD_SOFT;
    vec4 p = uViewProj * vec4(at, 1.0);
    ivec2 tile = clamp(ivec2(floor((p.xy / p.w * 0.5 + 0.5) * vec2(FIELD_GRID.xy) + soft.xy)), ivec2(0), FIELD_GRID.xy - 1);
    float far = length(at - uEye.xyz);
    int shell = clamp(int(floor(log2(max(far / uFieldMore.x, 1e-6)) * uFieldMore.y + 1.0 + soft.z)), 0, FIELD_GRID.z - 1);
    return int(uFieldMore.w) + (shell * FIELD_GRID.y + tile.y) * FIELD_GRID.x + tile.x;
}

/// Light of every fixture on a surface.
vec3 fieldLight(Surface s, float nv, float a, vec3 base, vec3 body, float coat, float turn) {
    Struck k = Struck(nv, a, coat, base, body);
    vec4 cell = fieldAt(cellOf(s.at, turn));
    int start = int(cell.x), count = int(cell.y) & 4095, weak = int(cell.y) >> 12;
    vec3 beams = vec3(0.0), panels = vec3(0.0), tubes = vec3(0.0);
    vec4 names = vec4(0.0);
    float facing = dot(s.view, s.normal);
    for (int i = 0; i < count; ++i) {
        if ((i & 7) == 0) names = fieldAt(start + (i >> 3));
        int two = int(names[(i >> 1) & 3]), at = lampAt((i & 1) == 0 ? two & 4095 : two >> 12);
        vec4 place = fieldAt(at), path = fieldAt(at + 1);
        vec3 from = s.at - place.xyz;
        float along = dot(from, path.xyz);
        if (place.w >= 0.0) {
            float far2 = dot(from, from);
            if (along <= 0.0 || along * along <= path.w * path.w * far2 || dot(from, s.normal) >= 0.0) continue;
            vec4 more = fieldAt(at + 3);
            float past = along - more.x;                // beyond the lens
            if (past <= 0.0) continue;
            vec4 third = fieldAt(at + 2), side = fieldAt(at + 4), high = fieldAt(at + 5);
            float far = sqrt(far2);
            vec3 l = -from / far, light;
            if (place.w < 0.5) {
                vec2 q = vec2(dot(from, side.xyz), dot(from, high.xyz)) / (along * more.z);
                float r = length(q);
                if (r >= 1.0) continue;
                light = third.rgb * (1.0 - smoothstep(1.0 - more.y, 1.0, r)) * fadeOver(past, third.w);
                if (side.w > 0.5) light *= goboAt(int(side.w), q, max(high.w, log2(max(uFieldMore.z * length(s.at - uEye.xyz) * 128.0 / (along * more.z), 1.0))));
            } else {
                ivec2 grid = ivec2(more.yz);
                vec4 tiles = fieldAt(at + 6), rest = fieldAt(at + 7);
                float window = past / third.w, edge = clamp(1.0 - window * window * window * window, 0.0, 1.0);
                vec2 steps = stepsOf(side.xyz, high.xyz);
                light = panelPicture(tiles, rest, grid, steps, vec2(dot(s.at, side.xyz) + side.w, dot(s.at, high.xyz) + high.w) * steps, third.y + third.z * past) * edge * edge;
            }
            vec3 one = sentBack(s, k, l, 0.0) * light;
            if (more.w > -0.5 && dot(one, vec3(1.0)) > 2e-4) one *= fieldShadow(int(more.w), s.at + s.normal * (0.06 + 0.25 * (1.0 - max(dot(s.normal, l), 0.0)) + 0.002 * past), turn);
            if (place.w < 0.5) beams += one; else panels += one;
        } else {
            // The place of the tube nearest to the point, then everything told by how far the line passes and how it leans.
            vec3 aside = from - path.xyz * along;
            float held = clamp(along, 0.0, path.w), d2 = max(dot(aside, aside), 1e-6), far2 = d2 + (along - held) * (along - held), x2 = far2 * -place.w;
            if (x2 >= 1.0) continue;
            float edge = 1.0 - x2 * x2, rise = dot(path.xyz, s.normal), high = -dot(aside, s.normal);
            float got = tubeOnto(-along, path.w, high, rise, d2, far2) * 6.3661977 * edge * edge;
            if (got < 1e-5) continue;
            vec4 mean = fieldAt(at + 2);
            if (mean.w < 0.0) got *= smoothstep(-0.2, 0.35, dot(from - path.xyz * held, fieldAt(at + 3).xyz) * inversesqrt(far2));
            // From afar, a point gets the mean light of the tube; its picture counts when it is nearer than twice its length.
            vec3 light = mean.rgb;
            float spread2 = 0.49 * far2, size2 = path.w * path.w;
            if (spread2 < size2 * 2.25) {
                vec4 rest = fieldAt(at + 7);
                float cells = fieldAt(at + 4).w, middle = held / path.w * cells - 0.5, spread = sqrt(far2) * 0.7 / path.w * cells;
                vec4 shown = tubePicture(fieldAt(at + 6), rest, cells, middle, spread);
                light = mix(shown.rgb / max(shown.a, 1e-3) * forceOf(rest), light, smoothstep(1.0, 2.25, spread2 / size2));
            }
            light *= i < weak ? got : got * cell.w;
            // The highlight: the point of the tube nearest to the mirrored look. The same as sentBack, with fewer divisions.
            float leans = dot(path.xyz, s.view), towards = dot(aside, s.view), across = 2.0 * facing * rise - leans, ahead = -2.0 * facing * high - towards;
            float t = clamp(along - ahead * across / max(1.0 - across * across, 1e-3), 0.0, path.w) - along;
            float near = inversesqrt(d2 + t * t), nl = max((high + rise * t) * near, 0.0), wide = min(k.a + abs(mean.w) * near, 1.0), rough = wide * 0.5;
            float d = 1.0 - min((nl + k.nv) * (nl + k.nv) / (2.0 + 2.0 * (leans * t - towards) * near), 1.0) * (1.0 - wide * wide);
            // Held under 60 without an edge; and a floor that shows its own picture of the tube needs no other.
            float bright = 0.25 * wide * k.a, dim = PI * d * d * (nl * (1.0 - rough) + rough) * (k.nv * (1.0 - rough) + rough);
            if (uCounts.z > 0.0) bright *= 1.0 - s.mirror;
            tubes += light * (k.body + k.base * (60.0 * bright / (60.0 * dim + bright + 1e-7) * nl * PI));
        }
    }
    // The beams and tubes that a crowded cell leaves out still count, in the strength of what it keeps.
    return beams * cell.z + panels + tubes;
}
