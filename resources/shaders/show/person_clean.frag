#version 330 core
// Spreads the shape one way, so that lonely points vanish and small holes close; `firm` then sharpens it again.
uniform sampler2D shapeTex;
uniform vec2 way;                       // one point, across or up
uniform float firm;
out vec4 fragColor;
void main() {
    vec2 at = gl_FragCoord.xy / vec2(textureSize(shapeTex, 0));
    float sum = 0.0, all = 0.0;
    for (int i = -4; i <= 4; ++i) {
        float weight = exp(-0.12 * float(i * i));
        sum += weight * texture(shapeTex, at + way * float(i)).r;
        all += weight;
    }
    float shape = sum / all;
    fragColor = vec4(firm > 0.5 ? smoothstep(0.3, 0.7, shape) : shape);
}
