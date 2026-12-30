#version 330 core
// The pressure pushes the fluid from where it piles up to where it lacks.
#include <fluid.glsl>
uniform sampler2D speedTex;
uniform sampler2D pressTex;
in vec2 uv;
out vec4 fragColor;
float next(vec2 step_, float here) {
    vec2 at = uv + step_;
    if (outside(at) && grid.w < 1.5) return grid.w < 0.5 ? here : 0.0;
    return mix(textureLod(pressTex, at, 0.0).x, here, smoothstep(0.3, 0.7, solidAt(at)));
}
void main() {
    float here = textureLod(pressTex, uv, 0.0).x;
    vec2 v = textureLod(speedTex, uv, 0.0).xy - 0.5 * vec2(next(vec2(grid.x, 0.0), here) - next(vec2(-grid.x, 0.0), here), next(vec2(0.0, grid.y), here) - next(vec2(0.0, -grid.y), here));
    fragColor = held(vec4(sane(v * (1.0 - smoothstep(0.3, 0.7, solidAt(uv))), 4.0), 0.0, 1.0));
}
