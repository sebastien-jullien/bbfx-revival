#version 330 core
in vec4 vertex;
in vec3 normal;
in vec2 uv0;
uniform mat4 worldViewProj;
uniform mat4 world;
uniform float time;
uniform float time_speed;            // time x speed, kept smooth when the speed changes
uniform float amplitude; // def 5.0
uniform float frequency; // def 0.1
uniform float speed; // def 6.0
out vec2 oUv0;
out vec3 oNormal;
void main() {
    vec3 pos = vertex.xyz;
    pos.y += amplitude * sin(frequency * pos.x + time_speed);
    gl_Position = worldViewProj * vec4(pos, 1.0);
    oUv0 = uv0;
    oNormal = mat3(world) * normal;
}
