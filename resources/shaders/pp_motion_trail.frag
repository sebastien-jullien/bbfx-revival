#version 330 core

uniform sampler2D tex0;
uniform sampler2D ownFrame;     // what this effect gave a moment before
uniform float trail_decay;
uniform float frames;           // sixtieths of a second since the picture before; 0 when the same picture is drawn again

in  vec2 oUv0;
out vec4 fragColor;

void main() {
    // Current frame
    vec4 current = texture(tex0, oUv0);

    // Previous frame with decay: one level of 256 at least, or a faint trail would never end
    vec4 prev = texture(ownFrame, oUv0);
    if (trail_decay > 0.0) prev = max(min(prev * pow(max(1.0 - trail_decay * 0.1, 0.0), frames), prev - (frames > 0.0 ? 1.0 / 255.0 : 0.0)), 0.0);

    // Real motion trail: blend current on top of fading history
    fragColor = max(current, prev);
}
