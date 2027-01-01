#version 330 core
// The air is drawn half size: the nearest and the farthest depth of the four points of the picture under each of its points.
// Where they differ, a thing covers a part of it only: its depth marks the place, and the light is worked out a second time there.
uniform sampler2D depthTex;
in vec2 uv;
out vec4 fragColor;
void main() {
    ivec2 last = textureSize(depthTex, 0) - 1, low = clamp(ivec2(uv * vec2(last + 1) - 0.5), ivec2(0), last), high = min(low + 1, last);
    vec4 four = vec4(texelFetch(depthTex, low, 0).r, texelFetch(depthTex, ivec2(high.x, low.y), 0).r, texelFetch(depthTex, ivec2(low.x, high.y), 0).r, texelFetch(depthTex, high, 0).r);
    float near = min(min(four.x, four.y), min(four.z, four.w)), far = max(max(four.x, four.y), max(four.z, four.w));
    bool edge = far - near > 0.03 * (1.00001 - near);
    fragColor = vec4(edge ? near : far, far, 0.0, 1.0);
    gl_FragDepth = edge ? 1.0 : 0.0;
}
