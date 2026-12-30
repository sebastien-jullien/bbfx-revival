#version 330 core
// The fluid carries its own speed.
#include <fluid.glsl>
uniform sampler2D speedTex;
uniform float dt;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 half_ = uv - 0.5 * dt * toPicture(textureLod(speedTex, uv, 0.0).xy);
    fragColor = held(vec4(sane(textureLod(speedTex, uv - dt * toPicture(textureLod(speedTex, half_, 0.0).xy), 0.0).xy, 4.0), 0.0, 1.0));
}
