#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
uniform vec4 head;                      // colour, w: opacity
uniform vec4 tail;                      // colour, w: grains of light
in vec3 vAlong;
in float vSeen;
out vec4 fragColor;
void main() {
    float across = 1.0 - vAlong.y * vAlong.y;
    float core = pow(max(across, 0.0), 6.0);
    vec3 c = mix(head.rgb, tail.rgb, smoothstep(0.0, 1.0, vAlong.x));
    float a = head.w * across * (1.0 - vAlong.x * vAlong.x);
    // The heart of the ribbon is nearly white, like a lit tube.
    c = c + (max(c.r, max(c.g, c.b)) - c) * core * 0.6;
    if (tail.w > 0.0) {
        float run = fract(vAlong.x * 5.0 - uTime.y * 0.5 + vAlong.z);
        a *= mix(1.0, 0.15 + 2.2 * pow(1.0 - run, 5.0), tail.w);
    }
    fragColor = vec4(c * a * vSeen, 0.0);
}
