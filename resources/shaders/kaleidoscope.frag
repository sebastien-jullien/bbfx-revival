#version 330 core
uniform sampler2D tex0;
uniform float time;
uniform float segments;
uniform float rotation;
uniform float zoom;
uniform float as_before;    // 1: stretched with the picture, as before BBFx 3.9
in vec2 oUv0;
out vec4 fragColor;
void main() {
    vec2 size = vec2(textureSize(tex0, 0)), shape = vec2(as_before > 0.5 ? 1.0 : size.x / size.y, 1.0);
    vec2 uv = (oUv0 - 0.5) * shape;
    float angle = atan(uv.y, uv.x) + radians(rotation) + time * 0.2;
    float r = length(uv) * zoom;
    float seg = max(floor(segments + 0.5), 2.0);        // a part cut short would show a seam
    float segAngle = 3.14159 * 2.0 / seg;
    angle = mod(angle, segAngle);
    if (angle > segAngle * 0.5) angle = segAngle - angle; // mirror
    vec2 texUv = vec2(cos(angle), sin(angle)) * r / shape + 0.5;
    fragColor = texture(tex0, texUv);
}
