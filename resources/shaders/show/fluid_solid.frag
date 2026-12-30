#version 330 core
// What the fluid goes round: the light parts of a picture, and the words.
uniform sampler2D pictureTex;
uniform sampler2D wordsTex;
uniform vec4 picture;                   // stretch across, down; 1: a picture; 1: words
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 p = (uv - 0.5) * picture.xy + 0.5;
    vec4 c = picture.z > 0.5 && all(greaterThanEqual(p, vec2(0.0))) && all(lessThanEqual(p, vec2(1.0))) ? textureLod(pictureTex, p, 0.0) : vec4(0.0);
    float solid = smoothstep(0.35, 0.65, dot(c.rgb, vec3(0.2126, 0.7152, 0.0722)) * c.a);
    if (picture.w > 0.5) solid = max(solid, textureLod(wordsTex, uv, 0.0).r);
    fragColor = vec4(solid);
}
