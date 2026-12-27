#version 330 core
// Blended spheres, box or torus, found by following one ray per pixel.
in vec2 oUv0;
out vec4 fragColor;

uniform float time;
uniform float shape;      // def 0    0 blended spheres, 1 box, 2 torus
uniform float softness;   // def 0.3
uniform float eye;        // def 2.5  distance of the camera
uniform float spin;       // def 0.5  turns per ten seconds

float sphere(vec3 p, vec3 c, float r) { return length(p - c) - r; }
float box(vec3 p, vec3 h) {
    vec3 q = abs(p) - h;
    return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);
}
float torus(vec3 p, float radius, float tube) { return length(vec2(length(p.xz) - radius, p.y)) - tube; }
float smoothUnion(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

float field(vec3 p) {
    float a = time * spin * 0.6283;
    p.xz = mat2(cos(a), -sin(a), sin(a), cos(a)) * p.xz;
    p.xy = mat2(0.921, -0.389, 0.389, 0.921) * p.xy;
    if (shape >= 2.0) return torus(p, 0.7, 0.2);
    if (shape >= 1.0) return box(p, vec3(0.5));
    return smoothUnion(sphere(p, vec3(-0.4, 0.0, 0.0), 0.5), sphere(p, vec3(0.4, 0.0, 0.0), 0.5), max(softness, 0.01));
}

vec3 normalAt(vec3 p) {
    vec2 e = vec2(0.001, 0.0);
    return normalize(vec3(field(p + e.xyy) - field(p - e.xyy),
                          field(p + e.yxy) - field(p - e.yxy),
                          field(p + e.yyx) - field(p - e.yyx)));
}

void main() {
    vec3 origin = vec3(0.0, 0.0, -eye);
    vec3 ray = normalize(vec3(oUv0 * 2.0 - 1.0, 1.5));
    float travelled = 0.0, d = 1.0;
    for (int i = 0; i < 96 && d > 0.0005 && travelled < 20.0; ++i) {
        d = field(origin + ray * travelled);
        travelled += d;
    }
    vec3 color = mix(vec3(0.02, 0.02, 0.05), vec3(0.08, 0.05, 0.16), oUv0.y);
    if (d < 0.01) {
        vec3 n = normalAt(origin + ray * travelled);
        float light = max(dot(n, normalize(vec3(0.5, 0.8, -0.6))), 0.0);
        float rim = pow(1.0 - max(dot(n, -ray), 0.0), 3.0);
        color = (0.5 + 0.5 * n) * (0.15 + 0.85 * light) + rim * vec3(0.5, 0.4, 0.9);
    }
    fragColor = vec4(color, 1.0);
}
