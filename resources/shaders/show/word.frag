#version 330 core
// A word in its colour, on its ground or alone: TextNode.cpp gives it to the nodes that take a picture.
uniform sampler2D wordTex;
uniform vec4 letters, ground;           // ground.w: 0, nothing behind the letters
in vec2 uv;
out vec4 fragColor;
void main() {
    float there = texture(wordTex, uv).r;
    fragColor = vec4(mix(ground.w > 0.5 ? ground.rgb : letters.rgb, letters.rgb, there), max(there, ground.w));
}
