#version 330 core
// A decoded video picture: brightness and two colour planes, turned into red, green and blue (BT.601).
uniform sampler2D lumaTex;
uniform sampler2D blueTex;
uniform sampler2D redTex;
uniform vec2 corner;                    // first visible pixel
uniform vec2 lumaSize;
out vec4 fragColor;
void main() {
    vec2 at = gl_FragCoord.xy + corner;
    float y = 1.164 * (texelFetch(lumaTex, ivec2(at), 0).r - 16.0 / 255.0);
    vec2 place = at / lumaSize;         // the colour planes may be half as wide, half as high, or both
    float cb = texture(blueTex, place).r - 128.0 / 255.0, cr = texture(redTex, place).r - 128.0 / 255.0;
    fragColor = vec4(clamp(vec3(y + 1.596 * cr, y - 0.391 * cb - 0.813 * cr, y + 2.018 * cb), 0.0, 1.0), 1.0);
}
