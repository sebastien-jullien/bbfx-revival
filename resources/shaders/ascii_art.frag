#version 330 core
// The picture written with characters: the brighter a place, the fuller its character.
uniform sampler2D tex0;
uniform float char_size;    // height of a character, in pixels
uniform float brightness;
in vec2 oUv0;
out vec4 fragColor;

// 5 x 7 dots each, five bits a row from the top: " .:+x=%*#@"
const int kCount = 10;
const uvec2 kGlyphs[kCount] = uvec2[kCount](
    uvec2(0u, 0u),
    uvec2(0u, 12672u),
    uvec2(12672u, 396u),
    uvec2(1020032u, 132u),
    uvec2(345088u, 17732u),
    uvec2(31744u, 31u),
    uvec2(133945u, 20072u),
    uvec2(1030816u, 686u),
    uvec2(359754u, 10591u),
    uvec2(712238u, 15895u)
);

void main() {
    vec2 size = vec2(textureSize(tex0, 0));
    vec2 cell = floor(max(char_size, 4.0) * vec2(0.75, 1.0) + 0.5);     // six columns and eight rows of dots
    vec2 place = oUv0 * size / cell;
    vec2 corner = floor(place);
    vec3 color = vec3(0.0);
    for (int i = 0; i < 4; ++i)
        color += texture(tex0, (corner + vec2(i % 2, i / 2) * 0.5 + 0.25) * cell / size).rgb * 0.25;

    float light = clamp(dot(color, vec3(0.299, 0.587, 0.114)) * brightness, 0.0, 1.0);
    uvec2 glyph = kGlyphs[min(int(light * float(kCount)), kCount - 1)];
    ivec2 spot = ivec2(fract(place) * vec2(6.0, 8.0));
    bool on = false;
    if (spot.x < 5 && spot.y < 7) {
        uint row = spot.y < 4 ? glyph.x >> uint(5 * spot.y) : glyph.y >> uint(5 * (spot.y - 4));
        on = ((row >> uint(4 - spot.x)) & 1u) == 1u;
    }
    // A character covers only part of its place: its color is raised so that the picture keeps its light.
    float top = max(max(color.r, color.g), max(color.b, 0.001));
    fragColor = vec4(on ? mix(color, color / top, 0.5) : vec3(0.0), 1.0);
}
