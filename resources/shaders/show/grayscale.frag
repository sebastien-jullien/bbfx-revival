#version 330 core
uniform sampler2D imageTex;
uniform vec2 look;                      // colour to grey, brightness
in vec2 uv;
out vec4 fragColor;
void main() {
    vec4 c = texture(imageTex, uv);
    fragColor = vec4(clamp(mix(c.rgb, vec3(dot(c.rgb, vec3(0.2126, 0.7152, 0.0722))), look.x) * look.y, 0.0, 1.0), c.a);
}
