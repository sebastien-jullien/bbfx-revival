#version 330 core
#include <stage_body.glsl>
uniform mat4 worldViewProj;
void main() { gl_Position = worldViewProj * vec4(placed(), 1.0); }
