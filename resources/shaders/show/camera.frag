#version 330 core
// The picture of a camera, or of the film that stands in for it: framed, turned and lit.
uniform sampler2D firstTex;             // brightness of a camera; the whole picture of a film
uniform sampler2D coloursTex;           // its two colours, half as wide and half as high
uniform vec4 source;                    // 1: a camera. 1: colours of high definition. 1: brightness from 0 to 255
uniform vec2 size;                      // points of the picture
uniform vec4 frame;                     // place looked at, from -1 to 1; closeness; angle
uniform vec4 tone;                      // light, contrast, colours; 1: mirror
out vec4 fragColor;

vec3 picture(vec2 at) {
    if (source.x < 0.5) return texture(firstTex, at).rgb;
    float y = texture(firstTex, at).r;
    vec2 c = texture(coloursTex, at).rg - 128.0 / 255.0;
    if (source.z < 0.5) {
        y = (y - 16.0 / 255.0) * 255.0 / 219.0;
        c *= 255.0 / 224.0;
    }
    return clamp(source.y > 0.5 ? vec3(y + 1.5748 * c.y, y - 0.1873 * c.x - 0.4681 * c.y, y + 1.8556 * c.x)
                                : vec3(y + 1.402 * c.y, y - 0.3441 * c.x - 0.7141 * c.y, y + 1.772 * c.x), 0.0, 1.0);
}

void main() {
    float shape = size.x / size.y, turnC = cos(frame.w), turnS = sin(frame.w);
    // Turned, the picture still fills its frame; what is out of the frame leaves room to move.
    vec2 reach = vec2(abs(turnC) * shape + abs(turnS), abs(turnS) * shape + abs(turnC)) * 0.5;
    float near = max(max(reach.x / shape, reach.y) * 2.0, 1.0) * frame.z;
    vec2 room = 0.5 - reach / (near * vec2(shape, 1.0));
    vec2 at = (gl_FragCoord.xy / size - 0.5) * vec2(shape, 1.0);
    at = mat2(turnC, -turnS, turnS, turnC) * at / near / vec2(shape, 1.0) + frame.xy * vec2(1.0, -1.0) * room;
    if (tone.w > 0.5) at.x = -at.x;
    vec3 colour = picture(at + 0.5);
    colour = mix(vec3(dot(colour, vec3(0.2126, 0.7152, 0.0722))), colour, tone.z);
    fragColor = vec4(clamp(((colour - 0.5) * tone.y + 0.5) * tone.x, 0.0, 1.0), 1.0);
}
