#version 330 core
uniform sampler2D tex0;
uniform float time;
uniform float amplitude;
uniform float frequency;
uniform float speed;
uniform float time_speed;     // time x speed, kept smooth when the speed changes
in vec2 oUv0;
out vec4 fragColor;
void main() {
    vec2 uv = oUv0;
    float dist = length(uv - 0.5);
    vec2 away = dist > 1e-5 ? (uv - 0.5) / dist : vec2(0.0);
    uv += amplitude * 0.01 * sin(dist * frequency * 20.0 - time_speed * 5.0) * away;
    fragColor = texture(tex0, uv);
}
