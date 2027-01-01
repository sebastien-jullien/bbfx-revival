#version 330 core
// Image cassée : bandes qui se décalent, blocs recopiés d'ailleurs, couleurs qui se séparent. À 0, l'image est intacte.
uniform sampler2D tex0;
uniform float time;
uniform float intensity;    // def 0.5
uniform float block_size;   // def 48.0
uniform float color_shift;  // def 0.5
uniform float speed;        // def 12.0
uniform float time_speed;     // time x speed, kept smooth when the speed changes

in vec2 oUv0;
out vec4 fragColor;

float chance(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

void main() {
    vec2 size = vec2(textureSize(tex0, 0)), uv = oUv0;
    float amount = clamp(intensity, 0.0, 1.0), turn = mod(floor(time_speed), 1024.0);
    float side = max(block_size, 2.0) * size.y / 1080.0;            // la même allure à toutes les tailles d'image

    // Des bandes de hauteurs inégales glissent sur le côté.
    float row = floor(uv.y * size.y / side * 0.5), band = floor(row / (1.0 + floor(chance(vec2(row, turn)) * 3.0)));
    float slide = chance(vec2(band, turn + 3.0)) < amount * 0.55 ? chance(vec2(band, turn + 7.0)) - 0.5 : 0.0;
    uv.x += slide * amount * 0.35;

    // Des blocs larges montrent un autre endroit de l'image.
    vec2 block = floor(uv * size / vec2(side * 3.0, side));
    if (chance(block + turn * 1.7) < amount * amount * 0.28)
        uv += (vec2(chance(block + turn), chance(block - turn)) - 0.5) * vec2(0.5, 0.2);
    uv = clamp(uv, 0.0, 1.0);

    float apart = color_shift * amount * (0.006 + abs(slide) * 0.05);
    vec3 color = vec3(texture(tex0, uv + vec2(apart, 0.0)).r, texture(tex0, uv).g, texture(tex0, uv - vec2(apart, 0.0)).b);
    color *= 1.0 - 0.25 * amount * step(0.5, fract(oUv0.y * size.y / 6.0)) * step(0.001, abs(slide));
    fragColor = vec4(color, 1.0);
}
