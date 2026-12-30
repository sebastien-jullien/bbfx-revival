#version 330 core
// A small copy of the picture, for the processor to look for movement: brightness, and the shape.
uniform sampler2D imageTex;
uniform sampler2D shapeTex;
uniform vec2 size;
out vec4 fragColor;
void main() {
    vec2 sum = vec2(0.0);
    for (int i = 0; i < 16; ++i) {
        vec2 at = (gl_FragCoord.xy - 0.5 + (vec2(i % 4, i / 4) + 0.5) / 4.0) / size;
        sum += vec2(dot(texture(imageTex, at).rgb, vec3(0.299, 0.587, 0.114)), texture(shapeTex, at).r);
    }
    fragColor = vec4(sum / 16.0, 0.0, 1.0);
}
