#version 330 core
// One pixel: the exposure reached, moving towards what the image asks for.
uniform sampler2D measureTex;       // logarithm of the brightness, in alpha
uniform sampler2D beforeTex;
uniform float automatic;
uniform float speed;                // 1: at once
out vec4 fragColor;
void main() {
    float sum = 0.0, total = 0.0;
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < 5; ++x) {
            vec2 at = (vec2(x, y) + 0.5) / 5.0;
            float weight = 1.5 - length(at - 0.5);
            sum += textureLod(measureTex, at, 0.0).a * weight;
            total += weight;
        }
    float wanted = clamp(0.16 / exp2(sum / total), 0.3, 5.0);
    wanted = mix(1.0, wanted, automatic);
    fragColor = vec4(mix(textureLod(beforeTex, vec2(0.5), 0.0).r, wanted, speed), 0.0, 0.0, 1.0);
}
