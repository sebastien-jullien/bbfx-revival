#version 330 core
// One round of the search for the pressure.
#include <fluid.glsl>
uniform sampler2D pressTex;
uniform sampler2D spreadTex;
in vec2 uv;
out vec4 fragColor;
float next(vec2 step_, float here) {
    vec2 at = uv + step_;
    if (outside(at) && grid.w < 1.5) return grid.w < 0.5 ? here : 0.0;
    return mix(textureLod(pressTex, at, 0.0).x, here, smoothstep(0.3, 0.7, solidAt(at)));
}
void main() {
    float here = textureLod(pressTex, uv, 0.0).x;
    float sum = next(vec2(grid.x, 0.0), here) + next(vec2(-grid.x, 0.0), here) + next(vec2(0.0, grid.y), here) + next(vec2(0.0, -grid.y), here);
    fragColor = vec4(sane((sum - textureLod(spreadTex, uv, 0.0).x) * 0.25, 1000.0));
}
