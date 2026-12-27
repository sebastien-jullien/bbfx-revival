#version 330 core
uniform sampler2D colorTex;
uniform sampler2D blurTex;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec4 soft = textureLod(blurTex, uv, 0.0);
    fragColor = vec4(mix(textureLod(colorTex, uv, 0.0).rgb, soft.rgb, soft.a), 1.0);
}
