#version 330 core
// The last picture, fainter and moved, under the new one.
uniform sampler2D beforeTex;
uniform sampler2D sourceTex;
uniform vec4 way;                       // decay in a sixtieth of a second, 1 / zoom, cos and sin of the turn
uniform vec4 shift;                     // across, down, blend: 0 add, 1 screen, 2 max; 1 when there is a source
uniform float shape;                    // width / height
uniform float frames;                   // sixtieths of a second since the last picture
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 p = (uv - 0.5) * vec2(shape, 1.0) * way.y;
    p = vec2(p.x * way.z + p.y * way.w, p.y * way.z - p.x * way.w) / vec2(shape, 1.0) + 0.5 - shift.xy;
    vec2 inside = step(vec2(0.0), p) * step(p, vec2(1.0));
    vec3 before = texture(beforeTex, p).rgb * inside.x * inside.y;
    vec4 s = shift.w > 0.5 ? texture(sourceTex, uv) : vec4(0.0);
    vec3 now = s.rgb * s.a;
    int blend = int(shift.z + 0.5);
    vec3 c;
    if (blend == 2) c = max(now, before * pow(way.x, frames));
    else {                              // what `frames` steps of a sixtieth would give, at any frame rate
        vec3 rest = max(blend == 1 ? (1.0 - now) * way.x : vec3(way.x), 1e-6);
        vec3 kept = pow(rest, vec3(frames));
        vec3 gone = mix((1.0 - kept) / max(1.0 - rest, 1e-4), vec3(frames), step(0.9999, rest));
        c = before * kept + now * gone;
    }
    fragColor = vec4(clamp(c, 0.0, 1.0), 1.0);
}
