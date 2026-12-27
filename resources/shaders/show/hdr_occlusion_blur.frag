#version 330 core
// Softens the contact shade without crossing the edges of objects.
uniform sampler2D shadeTex;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 texel = 1.0 / vec2(textureSize(shadeTex, 0));
    vec2 here = textureLod(shadeTex, uv, 0.0).rg;
    float sum = 0.0, total = 0.0;
    for (int y = -2; y <= 1; ++y)
        for (int x = -2; x <= 1; ++x) {
            vec2 near = textureLod(shadeTex, uv + (vec2(x, y) + 0.5) * texel, 0.0).rg;
            float weight = exp(-abs(near.g - here.g) / (0.02 * here.g + 0.05)) + 1e-4;
            sum += near.r * weight;
            total += weight;
        }
    fragColor = vec4(sum / total, here.g, 0.0, 1.0);
}
