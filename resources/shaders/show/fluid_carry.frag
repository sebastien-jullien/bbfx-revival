#version 330 core
// The fluid carries the ink. Read with a curve through the neighbours: a straight line between two points would blur it at each step.
#include <fluid.glsl>
uniform sampler2D speedTex;
uniform sampler2D inkTex;
uniform float dt;
in vec2 uv;
out vec4 fragColor;

vec4 curved(vec2 at, vec2 size) {
    vec2 p = at * size - 0.5, f = fract(p);
    p = floor(p) + 0.5;
    vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w1 = 1.0 + f * f * (-2.5 + 1.5 * f), w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w3 = f * f * (-0.5 + 0.5 * f);
    vec2 w12 = w1 + w2, a = (p - 1.0) / size, b = (p + w2 / w12) / size, c = (p + 2.0) / size;
    vec4 sum = textureLod(inkTex, vec2(b.x, a.y), 0.0) * w12.x * w0.y + textureLod(inkTex, vec2(a.x, b.y), 0.0) * w0.x * w12.y
        + textureLod(inkTex, b, 0.0) * w12.x * w12.y + textureLod(inkTex, vec2(c.x, b.y), 0.0) * w3.x * w12.y + textureLod(inkTex, vec2(b.x, c.y), 0.0) * w12.x * w3.y;
    sum /= w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y;
    // Never more nor less than the four points around.
    vec2 q = p / size, e = 1.0 / size;
    vec4 n0 = textureLod(inkTex, q, 0.0), n1 = textureLod(inkTex, q + vec2(e.x, 0.0), 0.0), n2 = textureLod(inkTex, q + vec2(0.0, e.y), 0.0), n3 = textureLod(inkTex, q + e, 0.0);
    return clamp(sum, min(min(n0, n1), min(n2, n3)), max(max(n0, n1), max(n2, n3)));
}

void main() {
    vec2 middle = uv - 0.5 * dt * toPicture(textureLod(speedTex, uv, 0.0).xy);
    vec2 from = uv - dt * toPicture(textureLod(speedTex, middle, 0.0).xy), size = vec2(textureSize(inkTex, 0));
    if (grid.w < 0.5) from = clamp(from, 0.5 / size, 1.0 - 0.5 / size);
    fragColor = grid.w > 0.5 && grid.w < 1.5 && outside(from) ? vec4(0.0) : held(curved(from, size));
}
