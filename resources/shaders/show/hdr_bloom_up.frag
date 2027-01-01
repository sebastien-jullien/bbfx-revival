#version 330 core
// Doubles the size with a soft tent, mixed with the sharper level below.
uniform sampler2D colorTex;
uniform sampler2D sharpTex;     // as large as the picture written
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
    fragColor = vec4(mix(texelFetch(sharpTex, ivec2(gl_FragCoord.xy), 0).rgb, c / 16.0, part), 1.0);
}
