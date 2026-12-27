#version 330 core
// Depth of field: each point is blurred according to its own distance from the sharp one.
uniform sampler2D tex0;
uniform sampler2D depthTex;
uniform float near_plane;   // both 0 when the distances are unknown
uniform float far_plane;
uniform float focus;        // sharp distance: 0 at the lens, 0.5 at 200 units, 1 at the horizon
uniform float range;        // on the same scale, how far from there the blur is full
uniform float blur_amount;
in vec2 oUv0;
out vec4 fragColor;

const int kTaps = 72;

float place(vec2 uv) {
    float z = textureLod(depthTex, uv, 0.0).r * 2.0 - 1.0;
    float far = 2.0 * near_plane * far_plane / (far_plane + near_plane - z * (far_plane - near_plane));
    return far / (far + 200.0);
}

float blurOf(float where) { return clamp(abs(where - focus) / max(range, 0.001), 0.0, 1.0); }

void main() {
    vec4 sharp = texture(tex0, oUv0);
    vec2 size = vec2(textureSize(tex0, 0));
    float reach = blur_amount * size.y / 180.0;
    if (far_plane <= 0.0 || reach < 0.5) { fragColor = sharp; return; }

    float here = place(oUv0), mine = blurOf(here) * reach;
    vec3 sum = sharp.rgb;
    float count = 1.0;
    for (int i = 0; i < kTaps; ++i) {
        float away = reach * sqrt((float(i) + 0.5) / float(kTaps)), turn = float(i) * 2.39996323;
        vec2 uv = oUv0 + vec2(cos(turn), sin(turn)) * away / size;
        float there = place(uv), spread = blurOf(there) * reach;
        if (there > here) spread = min(spread, mine);       // what is behind does not spill over what is in front
        sum += mix(sum / count, textureLod(tex0, uv, 0.0).rgb, smoothstep(away - 1.0, away + 1.0, spread));
        count += 1.0;
    }
    fragColor = vec4(sum / count, sharp.a);
}
