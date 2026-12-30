#version 330 core
// What comes out of each cell: the pressure will bring it back to nothing.
#include <fluid.glsl>
uniform sampler2D speedTex;
in vec2 uv;
out vec4 fragColor;
vec2 next(vec2 step_, vec2 here) {
    vec2 at = uv + step_;
    // A wall sends back what comes to it; an open border lets it go.
    if (grid.w < 0.5 && outside(at)) return -here;
    vec2 v = textureLod(speedTex, at, 0.0).xy;
    return mix(v, -here, smoothstep(0.3, 0.7, solidAt(at)));
}
void main() {
    vec2 here = textureLod(speedTex, uv, 0.0).xy;
    fragColor = vec4(0.5 * (next(vec2(grid.x, 0.0), here).x - next(vec2(-grid.x, 0.0), here).x + next(vec2(0.0, grid.y), here).y - next(vec2(0.0, -grid.y), here).y));
}
