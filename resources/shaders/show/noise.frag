#version 330 core
// Grey noise: perlin, worley, simplex, voronoi. The same values for the same seed on every card.
uniform vec4 field;                     // scale, shift across, shift down, time
uniform vec4 layers;                    // kind, octaves, how much finer, how much fainter
uniform int seed;
in vec2 uv;
out vec4 fragColor;

uint hash(ivec2 p, int s) {
    uint h = uint(p.x) * 374761393u + uint(p.y) * 668265263u + uint(s) * 982451653u;
    return (h ^ (h >> 13)) * 1274126177u;
}
float slope(ivec2 p, int s, vec2 d) {
    const vec2 kWays[8] = vec2[8](vec2(1, 0), vec2(-1, 0), vec2(0, 1), vec2(0, -1), vec2(1, 1), vec2(-1, 1), vec2(1, -1), vec2(-1, -1));
    return dot(kWays[int(hash(p, s) & 7u)], d);
}
float perlin(vec2 p, int s) {
    ivec2 i = ivec2(floor(p));
    vec2 f = p - vec2(i), u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(slope(i, s, f), slope(i + ivec2(1, 0), s, f - vec2(1, 0)), u.x),
               mix(slope(i + ivec2(0, 1), s, f - vec2(0, 1)), slope(i + ivec2(1, 1), s, f - vec2(1, 1)), u.x), u.y) * 0.5 + 0.5;
}
float corner(vec2 d, ivec2 p, int s) {
    float t = 0.5 - dot(d, d);
    return t < 0.0 ? 0.0 : t * t * t * t * slope(p, s, d);
}
float simplex(vec2 p, int s) {
    const float F = 0.3660254037844386, G = 0.21132486540518713;
    ivec2 i = ivec2(floor(p + (p.x + p.y) * F));
    vec2 a = p - (vec2(i) - float(i.x + i.y) * G);
    ivec2 way = a.x > a.y ? ivec2(1, 0) : ivec2(0, 1);
    float sum = corner(a, i, s) + corner(a - vec2(way) + G, i + way, s) + corner(a - 1.0 + 2.0 * G, i + 1, s);
    return 35.0 * sum + 0.5;
}
// Nearest point: its distance, or a tone of its own.
float cells(vec2 p, int s, bool tone) {
    ivec2 i = ivec2(floor(p));
    float least = 1e9;
    uint nearest = 0u;
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) {
        ivec2 c = i + ivec2(x, y);
        uint h = hash(c, s);
        vec2 d = vec2(c) + vec2(float(h & 65535u), float(h >> 16)) / 65535.0 - p;
        float far = dot(d, d);
        if (far < least) { least = far; nearest = h; }
    }
    return tone ? float(nearest & 65535u) / 65535.0 : min(1.0, sqrt(least));
}

void main() {
    vec2 p = (uv + field.yz) * field.x + vec2(0.0, field.w);
    int kind = int(layers.x + 0.5);
    float v = 0.0;
    if (kind == 1 || kind == 3) v = cells(p, seed, kind == 3);
    else {
        float strength = 1.0, fine = 1.0, total = 0.0;
        for (int i = 0; i < int(layers.y); ++i) {
            v += strength * (kind == 0 ? perlin(p * fine, seed + i) : simplex(p * fine, seed + 7 + i));
            total += strength;
            strength *= layers.w;
            fine *= layers.z;
        }
        v /= max(total, 1e-5);
    }
    fragColor = vec4(vec3(clamp(v, 0.0, 1.0)), 1.0);
}
