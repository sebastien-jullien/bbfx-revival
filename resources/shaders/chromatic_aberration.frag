#version 330 core
uniform sampler2D tex0;
uniform float intensity;
uniform float falloff;
uniform float as_before;    // 1: the falloff only adds to the intensity, as before BBFx 3.9
in vec2 oUv0;
out vec4 fragColor;
void main() {
    vec2 dir = oUv0 - 0.5;
    float d = length(dir);
    vec2 way = d > 1e-5 ? dir / d : vec2(0.0);
    float grown = as_before > 0.5 ? d * falloff : pow(max(2.0 * d, 1e-4), max(falloff - 1.0, 0.0));
    vec2 offset = way * intensity * 0.001 * grown;
    float r = texture(tex0, oUv0 + offset).r;
    float g = texture(tex0, oUv0).g;
    float b = texture(tex0, oUv0 - offset).b;
    fragColor = vec4(r, g, b, 1.0);
}
