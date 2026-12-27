#version 330 core
// Shader of the "shader" plugin template: rings that move out from the centre.
in vec2 oUv0;
out vec4 fragColour;

uniform float time;
uniform float rings;  // def 6.0
uniform float speed;  // def 1.0
uniform float hue;    // def 0.55

vec3 colour(float h) { return 0.5 + 0.5 * cos(6.28318 * (h + vec3(0.0, 0.33, 0.67))); }

void main() {
    float d = length(oUv0 - 0.5);
    float wave = 0.5 + 0.5 * sin(d * rings * 6.28318 - time * speed * 3.0);
    fragColour = vec4(colour(hue + d) * wave, 1.0);
}
