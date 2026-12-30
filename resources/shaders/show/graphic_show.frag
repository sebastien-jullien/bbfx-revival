#version 330 core
#include <show_common.glsl>
#include <graphic.glsl>
in vec2 vAt;
flat in float vAspect;
out vec4 fragColor;
void main() {
    fragColor = graphicAt(vAt, vAspect);
    if (fragColor.a < 0.004) discard;
}
