#version 330 core
#include <show_common.glsl>
#include <graphic.glsl>
in vec2 uv;
out vec4 fragColor;
void main() { fragColor = graphicAt(vec2((uv.x - 0.5) * g[4].x, 0.5 - uv.y), g[4].x); }
