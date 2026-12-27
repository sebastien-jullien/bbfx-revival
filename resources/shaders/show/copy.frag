#version 330 core
uniform sampler2D imageTex;
in vec2 uv;
out vec4 fragColor;
void main() { fragColor = textureLod(imageTex, uv, 0.0); }
