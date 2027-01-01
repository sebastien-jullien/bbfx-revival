#version 330 core

uniform sampler2D tex0;
uniform sampler2D ownFrame;     // what this effect gave a moment before
uniform float decay;
uniform float zoom;
uniform float rotation;
uniform float as_before;        // 1: turns with the proportions of the picture, as before BBFx 3.9
uniform float frames;           // sixtieths of a second since the picture before; 0 when the same picture is drawn again

in  vec2 oUv0;
out vec4 fragColor;

void main() {
    // Current frame
    vec4 current = texture(tex0, oUv0);

    // Sample previous frame with zoom + rotation from center
    vec2 center = vec2(0.5);
    vec2 size = vec2(textureSize(tex0, 0)), shape = vec2(as_before > 0.5 ? 1.0 : size.x / size.y, 1.0);
    vec2 uv = (oUv0 - center) * shape;

    // Apply zoom (scale towards center)
    uv *= pow(max(1.0 - zoom * 0.02, 0.01), frames);

    // Apply rotation
    float angle = rotation * 0.01 * frames;
    float ca = cos(angle), sa = sin(angle);
    uv = vec2(uv.x * ca - uv.y * sa, uv.x * sa + uv.y * ca);

    uv = uv / shape + center;

    // Sample feedback with decay
    vec4 prev = texture(ownFrame, clamp(uv, 0.0, 1.0));
    // The picture has 256 levels: without a step of one level at least, a faint trail would never end.
    vec4 feedback = decay > 0.0 ? max(min(prev * pow(max(1.0 - decay * 0.05, 0.0), frames), prev - (frames > 0.0 ? 1.0 / 255.0 : 0.0)), 0.0) : prev;

    // Blend: current frame on top of fading feedback
    fragColor = max(current, feedback);
}
