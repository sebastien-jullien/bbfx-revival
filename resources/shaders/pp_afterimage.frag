#version 330 core
// Motion trail: what moves leaves its last pictures behind, which fade away.
uniform sampler2D tex0;
uniform sampler2D ownFrame;     // what this effect gave for the picture before
uniform float intensity;        // part of it that is left after a sixtieth of a second
uniform float frames;           // sixtieths of a second since then; 0 when the same picture is drawn again
in vec2 oUv0;
out vec4 fragColor;

void main() {
    vec4 now = texture(tex0, oUv0);
    vec3 before = texture(ownFrame, oUv0).rgb;
    vec3 way = now.rgb - before;
    float part = frames > 0.0 ? 1.0 - pow(clamp(intensity, 0.001, 0.99), frames) : 0.0;
    // The picture has 256 levels: without a step of one level at least, a faint trail would never end.
    vec3 moved = max(abs(way) * part, vec3(frames > 0.0 ? 1.0 / 255.0 : 0.0));
    fragColor = vec4(before + sign(way) * min(abs(way), moved), now.a);
}
