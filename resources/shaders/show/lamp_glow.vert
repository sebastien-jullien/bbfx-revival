#version 330 core
in vec4 vertex;
in vec4 colour;
in vec2 uv0;
uniform mat4 worldViewProj;
out vec4 vColor;
out vec2 vUv;
void main() { gl_Position = worldViewProj * vertex; vColor = colour; vUv = uv0; }
