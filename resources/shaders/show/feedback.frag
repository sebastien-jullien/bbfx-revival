#version 330 core
// The last picture, fainter and moved, under the new one.
uniform sampler2D beforeTex;
uniform sampler2D sourceTex;
uniform vec4 way;                       // decay, 1 / zoom, cos and sin of the turn
uniform vec4 shift;                     // across, down, blend: 0 add, 1 screen, 2 max; 1 when there is a source
uniform float shape;                    // width / height
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 p = (uv - 0.5) * vec2(shape, 1.0) * way.y;
    p = vec2(p.x * way.z + p.y * way.w, p.y * way.z - p.x * way.w) / vec2(shape, 1.0) + 0.5 - shift.xy;
    vec2 inside = step(vec2(0.0), p) * step(p, vec2(1.0));
    vec3 before = texture(beforeTex, p).rgb * way.x * inside.x * inside.y;
    vec4 s = shift.w > 0.5 ? texture(sourceTex, uv) : vec4(0.0);
    vec3 now = s.rgb * s.a;
    int blend = int(shift.z + 0.5);
    vec3 c = blend == 0 ? now + before : blend == 1 ? 1.0 - (1.0 - now) * (1.0 - before) : max(now, before);
    fragColor = vec4(clamp(c, 0.0, 1.0), 1.0);
}
