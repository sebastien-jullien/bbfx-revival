#version 330 core
// How fast the fluid turns at each place.
#include <fluid.glsl>
uniform sampler2D speedTex;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 x = vec2(grid.x, 0.0), y = vec2(0.0, grid.y);
    fragColor = vec4(0.5 * (textureLod(speedTex, uv + x, 0.0).y - textureLod(speedTex, uv - x, 0.0).y - textureLod(speedTex, uv + y, 0.0).x + textureLod(speedTex, uv - y, 0.0).x));
}
