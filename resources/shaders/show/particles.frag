#version 330 core
#include <show_common.glsl>
#include <scene.glsl>
uniform vec4 look;                      // x: 0 light, 1 dust, 2 beads, 3 points
in vec2 vCorner;
in vec4 vColor;
flat in vec3 vMiddle;
flat in vec3 vRight;
flat in vec3 vUp;
out vec4 fragColor;
void main() {
    float r2 = dot(vCorner, vCorner);
    if (r2 > 1.0) discard;
    if (look.x > 2.5) {
        fragColor = vec4(vColor.rgb, 1.0);
        return;
    }
    if (look.x > 1.5) {                 // a small ball in the light of the scene
        vec3 away = cross(vRight, vUp);
        vec3 n = normalize(vRight * vCorner.x + vUp * vCorner.y + away * sqrt(1.0 - r2));
        vec3 sum = softLight(n) + around(reflect(-away, n), 0.35) * 0.12;
        for (int i = 0; i < min(int(uCounts.x), 6); ++i) {
            vec3 l, light = lightAt(i, vMiddle, l);
            sum += light * max(dot(n, l), 0.0);
        }
        fragColor = vec4(toScreen(toLinear(vColor.rgb) * sum), 1.0);
        return;
    }
    float soft = (1.0 - r2) * (1.0 - r2);
    float a = vColor.a * soft;
    fragColor = vec4(vColor.rgb * a, look.x > 0.5 ? a : 0.0);
}
