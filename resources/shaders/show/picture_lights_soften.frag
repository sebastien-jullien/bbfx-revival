#version 330 core
// Melts a small picture: only its large colors remain.
uniform sampler2D pictureTex;
uniform vec2 reach;                     // radius, in parts of the picture
in vec2 uv;
out vec4 fragColor;
void main() {
    vec4 sum = vec4(0.0);
    float all_ = 0.0;
    for (int y = -8; y <= 8; ++y)
        for (int x = -8; x <= 8; ++x) {
            vec2 p = vec2(x, y) / 8.0;
            float w = exp(-dot(p, p) * 2.5);
            sum += w * textureLod(pictureTex, clamp(uv + p * reach, 0.0, 1.0), 0.0);
            all_ += w;
        }
    fragColor = sum / all_;
}
