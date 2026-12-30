#version 330 core
// Adds up eight points by eight; the last pass adds up all that is left.
uniform sampler2D imageTex;
uniform sampler2D inkTex;               // for 3: all the ink, passed on beside it
uniform int kind;                       // 0: eight by eight, 1: all, 2: eight by eight, lengths of speeds, 3: all, as a mean
out vec4 fragColor;
void main() {
    ivec2 size = textureSize(imageTex, 0), from = kind == 1 || kind == 3 ? ivec2(0) : ivec2(gl_FragCoord.xy) * 8, to = kind == 1 || kind == 3 ? size : min(from + 8, size);
    vec4 sum = vec4(0.0);
    for (int y = from.y; y < to.y; ++y)
        for (int x = from.x; x < to.x; ++x) {
            vec4 one = texelFetch(imageTex, ivec2(x, y), 0);
            sum += kind == 2 ? vec4(length(one.xy), 1.0, 0.0, 0.0) : one;
        }
    fragColor = kind == 3 ? vec4(sum.x / max(sum.y, 1.0), texelFetch(inkTex, ivec2(0), 0).a, 0.0, 1.0) : sum;
}
