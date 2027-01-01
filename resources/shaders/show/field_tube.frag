#version 330 core
// Soft glow of a tube in the air around it: how close the look passes says it all.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
#include <field_air.glsl>
flat in vec4 vPlace, vPath, vThird, vFacing, vTiles, vRest;
flat in float vForce;
out vec4 fragColor;
void main() {
    Ray ray = rayHere();
    vec4 path = vPath, third = vThird;
    float glow = min(third.z * 0.25, 40.0);
    // Nearest points of the look and of the tube.
    vec3 o = ray.from - vPlace.xyz;
    float along = dot(o, path.xyz), across = dot(ray.way, path.xyz), ahead = dot(o, ray.way), den = 1.0 - across * across;
    float s = clamp(den > 1e-4 ? (along - ahead * across) / den : along, 0.0, path.w), t = s * across - ahead;
    vec3 off = o + ray.way * t - path.xyz * s;
    float far2 = dot(off, off), window = clamp(1.0 - far2 / (glow * glow), 0.0, 1.0);
    if (window <= 0.0 || ray.start >= ray.end) discard;
    float w = sqrt(far2 + third.y * third.y * 2.0 + 0.4), seen = atan((ray.end - ray.start) * w, w * w + (ray.end - t) * (ray.start - t)) / w;
    vec3 q = ray.from + ray.way * clamp(t, ray.start, ray.end);
    if (vFacing.w > 0.5) seen *= smoothstep(-0.35, 0.45, dot(off, vFacing.xyz) / max(sqrt(far2), 1e-3) + 0.35 * exp(-far2 / (third.y * third.y * 4.0)));
    float size = path.w / third.w;
    vec3 light = vForce * tubePicture(vTiles, vRest, third.w, s / size - 0.5, (sqrt(far2) * 1.6 + third.y * 2.0 + 3.0) / size).rgb;
    light *= seen * window * window * third.x * 2.6 * AIR * uAirMore.y * 6.0 * dustAt(q) * throughMist(max(t, 0.0));
    fragColor = vec4(min(light, vec3(200.0)), 0.0);
}
