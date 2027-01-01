#version 330 core
uniform sampler2D tex0;
uniform float time;
uniform float distortion;
uniform float speed;
uniform float time_speed;     // time x speed, kept smooth when the speed changes
in vec2 oUv0;
out vec4 fragColor;

void main() {
    // Procedural water-like distortion (replaces normal map dependency)
    vec2 uv = oUv0;
    vec2 wave;
    wave.x = sin(uv.y * 20.0 + time_speed * 2.0) * cos(uv.x * 15.0 + time_speed * 1.5);
    wave.y = cos(uv.x * 18.0 + time_speed * 1.8) * sin(uv.y * 22.0 + time_speed * 2.2);
    uv += wave * distortion * 0.01;
    fragColor = texture(tex0, uv);
}
