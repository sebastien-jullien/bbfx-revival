#version 330 core
// The solid things, shaded and veiled, go back where the floating ones will be added.
#include <show_common.glsl>
uniform sampler2D colorTex;
in vec2 uv;
out vec4 fragColor;
void main() { fragColor = vec4(toScreen(textureLod(colorTex, uv, 0.0).rgb), 1.0); }
