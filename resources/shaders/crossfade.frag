#version 330 core
// Fades from one picture to another. The opacity is the material's diffuse alpha.
uniform sampler2D tex0;
uniform sampler2D tex1;
uniform float beta;
uniform vec4 materialDiffuse;
in vec2 oUv0;
out vec4 fragColor;

void main() {
    vec4 image = mix(texture(tex0, oUv0), texture(tex1, oUv0), beta);
    fragColor = vec4(image.rgb, image.a * materialDiffuse.a);
}
