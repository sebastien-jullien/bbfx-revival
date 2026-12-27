#version 330 core
// The picture at half size, with how blurred each point is: below 0 in front of the focus, above behind.
uniform sampler2D colorTex;
uniform sampler2D depthTex;
uniform vec2 planes;        // near and far
uniform float focus;
uniform float strength;     // pixels of blur far behind the focus
in vec2 uv;
out vec4 fragColor;

void main() {
    float z = textureLod(depthTex, uv, 0.0).r * 2.0 - 1.0;
    float far = 2.0 * planes.x * planes.y / (planes.y + planes.x - z * (planes.y - planes.x));
    fragColor = vec4(textureLod(colorTex, uv, 0.0).rgb, clamp((far - focus) / far * strength, -14.0, 14.0));
}
