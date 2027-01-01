#version 330 core
// The picture seen in the floor, in linear light, before the beams join it.
#include <show_common.glsl>
uniform sampler2D imageTex;
in vec2 uv;
out vec4 fragColor;
void main() { fragColor = vec4(min(toLinear(textureLod(imageTex, uv, 0.0).rgb), vec3(400.0)), 1.0); }
