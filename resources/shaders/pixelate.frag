#version 330 core
uniform sampler2D tex0;
uniform float pixel_size;
uniform float as_before;    // 1: as wide as the picture stretches them, as before BBFx 3.9
in vec2 oUv0;
out vec4 fragColor;
void main() {
    vec2 size = vec2(textureSize(tex0, 0));
    float ps = max(pixel_size, 1.0) / 512.0;
    vec2 cell = vec2(as_before > 0.5 ? ps : ps * size.y / size.x, ps);
    vec2 uv = floor(oUv0 / cell) * cell + cell * 0.5;
    fragColor = texture(tex0, uv);
}
