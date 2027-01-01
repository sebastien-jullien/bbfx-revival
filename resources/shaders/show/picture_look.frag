#version 330 core
// A picture reworked: a colour or a tone made transparent, then the grain of a screen.
#include <show_common.glsl>
uniform sampler2D pictureTex;
uniform vec4 key;                       // 0 none, 1 a colour, 2 the dark, 3 the light; reach, softness, spill
uniform vec3 keyColor;
uniform vec4 look;                      // 0 plain, 1 tube, 2 diodes; lines, strength, seconds
uniform vec2 size;
in vec2 uv;
out vec4 fragColor;

vec2 tone(vec3 c) { return vec2(dot(c, vec3(-0.169, -0.331, 0.5)), dot(c, vec3(0.5, -0.419, -0.081))); }

vec4 keyed(vec2 at) {
    vec4 c = texture(pictureTex, at);
    int which = int(key.x + 0.5);
    if (which == 1) {
        vec2 k = tone(keyColor), t = tone(c.rgb);
        float far = length(t - k);
        c.a *= smoothstep(key.y, key.y + max(key.z, 0.001), far);
        // What is left of the key colour on the edges turns grey.
        float strong = length(k);
        vec2 way = strong > 0.03 ? k / strong : vec2(0.0);      // white, grey and black have no hue to clean
        float spill = max(dot(t, way) - 0.02, 0.0) * key.w;
        vec2 fixed_ = t - way * spill;
        float y = dot(c.rgb, vec3(0.299, 0.587, 0.114));
        c.rgb = clamp(vec3(y + 1.402 * fixed_.y, y - 0.344 * fixed_.x - 0.714 * fixed_.y, y + 1.772 * fixed_.x), 0.0, 1.0);
    } else if (which == 2) c.a *= smoothstep(key.y, key.y + max(key.z, 0.001), luma(c.rgb));
    else if (which == 3) c.a *= 1.0 - smoothstep(1.0 - key.y - max(key.z, 0.001), 1.0 - key.y, luma(c.rgb));
    return c;
}

void main() {
    int which = int(look.x + 0.5);
    vec4 plain = keyed(uv);
    if (which == 0) { fragColor = plain; return; }
    float lines = max(look.y, 8.0);
    vec4 c;
    if (which == 1) {
        // Bulged glass, colours that part at the edges, bright lines, a slow roll.
        vec2 q = uv * 2.0 - 1.0, bent = q * (1.0 + 0.045 * look.z * dot(q.yx, q.yx));
        vec2 at = bent * 0.5 + 0.5;
        vec2 inside = smoothstep(vec2(0.0), vec2(0.012), at) * smoothstep(vec2(0.0), vec2(0.012), 1.0 - at);
        float wobble = (softNoise(vec3(at.y * 30.0, look.w * 9.0, 0.0)) - 0.5) * 0.0025 * look.z;
        vec2 part = vec2(0.0016 * look.z, 0.0);
        c = keyed(at + vec2(wobble, 0.0));
        c.r = keyed(at + vec2(wobble, 0.0) + part).r;
        c.b = keyed(at + vec2(wobble, 0.0) - part).b;
        float row = fract(at.y * lines) - 0.5, bright = luma(c.rgb);
        float beam = exp(-row * row * mix(14.0, 5.0, bright)) * 1.5;
        vec3 slot = vec3(0.75);
        int column = int(mod(gl_FragCoord.x, 3.0));
        slot[column] = 1.35;
        float roll = 0.92 + 0.12 * smoothstep(0.0, 0.25, abs(fract(at.y * 0.5 - look.w * 0.13) - 0.5));
        c.rgb *= beam * slot * roll;
        c.rgb *= inside.x * inside.y;
        c.a *= inside.x * inside.y;
    } else {
        // One round diode per dot of the wall.
        vec2 dots = vec2(floor(lines * size.x / size.y), lines), cell = uv * dots, f = fract(cell) - 0.5;
        c = keyed((floor(cell) + 0.5) / dots);
        float disc = 1.0 - smoothstep(0.30, 0.46, length(f));
        c.rgb = c.rgb * (disc * 1.6 + 0.02);
    }
    fragColor = mix(plain, c, clamp(look.z, 0.0, 1.0));
}
