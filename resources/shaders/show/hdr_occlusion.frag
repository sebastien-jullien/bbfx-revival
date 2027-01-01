#version 330 core
// Contact shade: how much of the space around a point is hidden by its neighbours. Half size.
#include <show_common.glsl>
uniform sampler2D depthTex;
uniform mat4 invProj;
uniform vec2 texel;         // of the depth texture
uniform float reach;        // scene units
uniform float scale;        // pixels of the depth texture covered by one unit at a distance of one unit
in vec2 uv;
out vec4 fragColor;

vec3 place(vec2 at) {
    vec4 p = invProj * vec4(at * 2.0 - 1.0, textureLod(depthTex, at, 0.0).r * 2.0 - 1.0, 1.0);
    return p.xyz / p.w;
}

void main() {
    if (textureLod(depthTex, uv, 0.0).r >= 1.0) { fragColor = vec4(1.0, 1e6, 0.0, 1.0); return; }
    vec3 here = place(uv);
    vec3 right = place(uv + vec2(texel.x, 0.0)) - here, left = here - place(uv - vec2(texel.x, 0.0));
    vec3 down = place(uv + vec2(0.0, texel.y)) - here, up = here - place(uv - vec2(0.0, texel.y));
    vec3 across = abs(right.z) < abs(left.z) ? right : left, along = abs(down.z) < abs(up.z) ? down : up;
    vec3 normal = normalize(cross(along, across));
    if (dot(normal, here) > 0.0) normal = -normal;

    float radius = min(reach * scale / -here.z, 160.0 * max(1.0, 1.0 / (1080.0 * texel.y)));     // same share of the picture above 1080 lines
    float turn = pixelNoise(gl_FragCoord.xy) * 2.0 * PI, hidden = 0.0;
    if (radius > 1.0)
        for (int i = 0; i < 12; ++i) {
            float part = (float(i) + 0.5) / 12.0, angle = turn + part * 7.0 * 2.0 * PI;
            vec3 to = place(uv + vec2(cos(angle), sin(angle)) * part * radius * texel) - here;
            float away2 = dot(to, to);
            float fade = max(1.0 - away2 / (reach * reach), 0.0);
            hidden += max(dot(to, normal) / sqrt(away2 + 1e-4) - 0.12, 0.0) * fade;
        }
    fragColor = vec4(clamp(1.0 - hidden * 2.2 / 12.0, 0.0, 1.0), -here.z, 0.0, 1.0);
}
