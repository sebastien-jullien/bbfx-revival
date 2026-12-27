#version 330 core
// Plasma: four waves that cross each other.
in vec2 oUv0;
out vec4 fragColor;

uniform float time;
uniform float speed;   // def 1.0
uniform float zoom;    // def 1.0
uniform float push;    // def 0.0  shifts the colours, -1..1

void main() {
    vec2 p = (oUv0 - 0.5) * 8.0 * zoom;
    float t = time * speed;
    float v = sin(p.x + t)
            + sin(p.y + t * 0.7)
            + sin((p.x + p.y) * 0.6 + t * 0.8)
            + sin(length(p) * 1.2 - t);
    vec3 phase = vec3(0.0, 2.094, 4.188) + v * 1.57 + push * 1.57;
    fragColor = vec4(0.5 + 0.5 * sin(phase), 1.0);
}
