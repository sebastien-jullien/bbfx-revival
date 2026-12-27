#version 330 core
// One face of the surroundings: from a 360 picture, or one of the four made here.
#include <show_common.glsl>
#include <cube_face.glsl>
uniform sampler2D pictureTex;
uniform int kind;
in vec2 uv;
out vec4 fragColor;

// A soft rectangle of light on the sphere: centre, half width, half height.
float panel(vec3 d, vec3 to, vec2 size, float soft) {
    vec3 side = normalize(cross(vec3(0, 1, 0), to)), up = cross(to, side);
    float front = dot(d, to);
    if (front <= 0.0) return 0.0;
    vec2 q = abs(vec2(dot(d, side), dot(d, up)) / front) - size;
    return 1.0 - smoothstep(0.0, soft, max(q.x, q.y));
}

void main() {
    vec3 d = faceDirection(uv);
    vec3 color;
    if (kind == 0) {
        vec2 at = vec2(atan(d.z, d.x) / (2.0 * PI) + 0.5, acos(clamp(d.y, -1.0, 1.0)) / PI);
        color = min(textureLod(pictureTex, at, 1.0).rgb, vec3(300.0));
    } else if (kind == 1) {                                                     // three soft boxes in the dark
        color = mix(vec3(0.03, 0.028, 0.026), vec3(0.24, 0.25, 0.28), smoothstep(-0.5, 1.0, d.y));
        color += vec3(0.32, 0.33, 0.36) * exp(-pow(d.y * 5.0, 2.0)) * smoothstep(-0.2, 1.0, d.z);     // the wall behind the camera
        color += vec3(9.0) * panel(d, normalize(vec3(-1.0, 0.9, 0.5)), vec2(0.45, 0.7), 0.08);
        color += vec3(3.6, 4.0, 5.0) * panel(d, normalize(vec3(1.0, 0.35, 0.2)), vec2(0.16, 0.9), 0.05);
        color += vec3(2.4) * panel(d, vec3(0.0, 0.9995, 0.03), vec2(0.8, 0.25), 0.1);
    } else if (kind == 2) {                                                     // neon tubes, pink and blue
        color = vec3(0.006, 0.005, 0.012);
        color += vec3(14.0, 1.2, 7.0) * panel(d, normalize(vec3(-1.0, 0.25, 0.1)), vec2(0.03, 1.1), 0.03);
        color += vec3(0.8, 6.0, 14.0) * panel(d, normalize(vec3(1.0, 0.2, -0.2)), vec2(0.03, 1.1), 0.03);
        color += vec3(7.0, 2.0, 12.0) * panel(d, normalize(vec3(0.1, 0.75, -1.0)), vec2(1.2, 0.03), 0.03);
        color += vec3(0.05, 0.02, 0.09) * smoothstep(0.35, 0.0, abs(d.y));
    } else if (kind == 3) {                                                     // a thin ring of light behind: silhouettes
        color = vec3(0.004, 0.0045, 0.006);
        float rim = abs(acos(clamp(dot(d, normalize(vec3(0.0, 0.12, -1.0))), -1.0, 1.0)) - 1.05);
        color += vec3(6.0, 6.6, 8.0) * exp(-rim * rim * 90.0) * smoothstep(-0.35, 0.3, d.y);
    } else {                                                                    // dusk: ember horizon under a blue vault
        float h = d.y, sun = max(dot(d, normalize(vec3(0.6, 0.06, -0.8))), 0.0);
        color = mix(vec3(0.9, 0.32, 0.12), vec3(0.025, 0.05, 0.16), smoothstep(-0.02, 0.55, h));
        color = mix(color, vec3(0.02, 0.016, 0.02), smoothstep(0.0, -0.08, h));
        color += (vec3(2.2, 0.8, 0.25) * pow(sun, 8.0) + vec3(60.0, 28.0, 10.0) * smoothstep(0.9985, 0.9993, sun)) * smoothstep(-0.03, 0.02, h);
    }
    fragColor = vec4(color, 1.0);
}
