#version 330 core
// An object of the scene; its matter needs its place in the world and in itself.
in vec4 vertex;
in vec3 normal;
in vec2 uv0;
uniform mat4 worldViewProj;
uniform mat4 world;
out vec3 vPlace;
out vec3 vOwn;
out vec3 vNormal;
out vec2 vUv;
void main() {
    gl_Position = worldViewProj * vertex;
    vPlace = (world * vertex).xyz;
    vOwn = vertex.xyz * vec3(length(world[0].xyz), length(world[1].xyz), length(world[2].xyz));
    vNormal = transpose(inverse(mat3(world))) * normal;
    vUv = uv0;
}
