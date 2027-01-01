#version 330 core
// Terrain whose relief follows the bass, the mids and the highs
in vec4 vertex;
in vec3 normal;
in vec2 uv0;
uniform mat4 worldViewProj;
uniform mat4 world;
uniform float time;
uniform float bass;    // def 0.0
uniform float mid;     // def 0.0
uniform float high;    // def 0.0
uniform float relief;  // def 0.3
uniform float drift;   // def 0.4
uniform float time_speed;     // time x speed, kept smooth when the speed changes
out vec2 oUv0;
out vec3 oNormal;

float hash(vec2 p) {
    p -= 1024.0 * floor(p / 1024.0 + 0.5);      // far from 0, a sine has no fine steps left
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float hills(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y) - 0.5;
}

// Low bands raise wide hills, high bands sharpen small ones.
float height(vec2 p) {
    p.y -= mod(time_speed, 1024.0);
    return relief * ((0.35 + bass) * hills(p * 4.0) + (0.1 + 0.6 * mid) * hills(p * 9.0) + 0.35 * high * hills(p * 21.0));
}

void main() {
    vec2 p = vertex.xz;
    const float e = 0.01;
    float h = height(p);
    vec3 n = normalize(vec3(h - height(p + vec2(e, 0.0)), e, h - height(p + vec2(0.0, e))));
    gl_Position = worldViewProj * vec4(vertex.xyz + vec3(0.0, h, 0.0), 1.0);
    oUv0 = uv0;
    oNormal = mat3(world) * n;
}
