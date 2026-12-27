#version 330 core
// Scene change: the held image melts into the new one, then black.
uniform sampler2D tex0;
uniform sampler2D heldTex;
uniform float held;
uniform float black;
in vec2 oUv0;
out vec4 fragColor;

void main() {
    vec3 image = mix(texture(tex0, oUv0).rgb, texture(heldTex, oUv0).rgb, held);
    fragColor = vec4(image * (1.0 - black), 1.0);
}
