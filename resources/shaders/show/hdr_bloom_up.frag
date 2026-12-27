#version 330 core
// Doubles the size with a soft tent, laid over the sharper level below.
uniform sampler2D colorTex;
uniform float part;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 t = 1.0 / vec2(textureSize(colorTex, 0));
    vec3 c = texture(colorTex, uv).rgb * 4.0;
    c += (texture(colorTex, uv + vec2(t.x, 0)).rgb + texture(colorTex, uv - vec2(t.x, 0)).rgb
        + texture(colorTex, uv + vec2(0, t.y)).rgb + texture(colorTex, uv - vec2(0, t.y)).rgb) * 2.0;
    c += texture(colorTex, uv + t).rgb + texture(colorTex, uv - t).rgb
       + texture(colorTex, uv + vec2(t.x, -t.y)).rgb + texture(colorTex, uv + vec2(-t.x, t.y)).rgb;
    fragColor = vec4(c / 16.0, part);
}
