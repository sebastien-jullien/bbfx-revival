#version 330 core
// Streaks the image along the path of the camera since the last picture.
#include <show_common.glsl>
uniform sampler2D colorTex;
uniform sampler2D depthTex;
uniform mat4 toBefore;      // from here to the last picture, in clip space
uniform float shutter;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec4 before = toBefore * vec4(uv * 2.0 - 1.0, textureLod(depthTex, uv, 0.0).r * 2.0 - 1.0, 1.0);
    vec2 path = before.w > 0.0 ? (uv - (before.xy / before.w * 0.5 + 0.5)) * shutter : vec2(0.0);
    float far = length(path);
    if (far > 0.05) path *= 0.05 / far;
    vec3 sum = vec3(0.0);
    float start = pixelNoise(gl_FragCoord.xy) - 0.5;
    for (int i = 0; i < 12; ++i) sum += textureLod(colorTex, uv + path * ((float(i) + 0.5 + start) / 12.0 - 0.5), 0.0).rgb;
    fragColor = vec4(sum / 12.0, 1.0);
}
