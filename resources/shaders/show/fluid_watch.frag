#version 330 core
// The light of a film, softened, and the same a moment before.
uniform sampler2D pictureTex;
uniform sampler2D watchTex;
uniform vec4 picture;                   // stretch across, down; part of the way the older light makes towards the new; 1: first time
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 cell = 1.0 / vec2(textureSize(watchTex, 0));
    float light = 0.0, all_ = 0.0;
    for (int y = -3; y <= 3; ++y)
        for (int x = -3; x <= 3; ++x) {
            float w = exp(-float(x * x + y * y) / 5.0);
            vec2 p = (uv + vec2(x, y) * 0.75 * cell - 0.5) * picture.xy + 0.5;
            vec4 c = textureLod(pictureTex, clamp(p, 0.0, 1.0), 0.0);
            light += w * dot(c.rgb, vec3(0.2126, 0.7152, 0.0722)) * c.a;
            all_ += w;
        }
    light /= all_;
    vec2 was = textureLod(watchTex, uv, 0.0).rg;
    fragColor = vec4(light, picture.w > 0.5 ? light : mix(was.g, light, picture.z), 0.0, 1.0);
}
