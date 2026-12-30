#version 330 core
// A particle is a square facing the camera, stretched along its path if it leaves a trail.
#include <show_common.glsl>
#include <scene.glsl>
#include <particles.glsl>
uniform sampler2D placeTex;
uniform sampler2D speedTex;
uniform sampler2D colorATex;
uniform sampler2D colorBTex;
uniform vec4 grain;                     // size, trail in seconds, look, sound
uniform vec4 tintA;                     // first colour, w: by age, speed, shape or chance
uniform vec4 tintB;                     // second colour, w: opacity, or for sharp points the part of them that shows
uniform vec4 more;                      // passage between the shapes (-1: no shape), glow, how many, usual speed
uniform sampler2D pictureTex;           // the linked picture
uniform vec4 points;                    // 1: it is the first shape, 1: the second, what is darker shows nothing, size of a sharp point in pixels
uniform mat4 viewProj;
uniform mat4 projection;
uniform vec3 eye;
out vec2 vCorner;
out vec4 vColor;
flat out vec3 vMiddle;
flat out vec3 vRight;
flat out vec3 vUp;
void main() {
    const vec2 kCorners[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));
    int i = gl_VertexID / 6;
    vec2 corner = kCorners[gl_VertexID % 6];
    ivec2 at = ivec2(i % 1024, i / 1024);
    vec4 place = texelFetch(placeTex, at, 0), speed = texelFetch(speedTex, at, 0);
    float luck = hash11(float(i) * 0.317 + 3.1), old = speed.w > 0.0 ? clamp(place.w / speed.w, 0.0, 1.0) : 0.5;
    float size = grain.x * 0.5 * (grain.z > 2.5 ? 1.0 : 0.5 + luck);
    if (speed.w > 0.0) size *= smoothstep(0.0, 0.08, old) * (1.0 - smoothstep(0.7, 1.0, old));
    else size *= 1.0 + speed.w;
    size *= 1.0 + grain.w * soundBand(luck);
    vec4 live = points.x + points.y > 0.5 ? textureLod(pictureTex, onPicture(uint(i)), 0.0) : vec4(1.0);
    if (points.x + points.y > 0.5 && points.z > 0.0) {
        float kept = smoothstep(points.z * 0.6, points.z, lightOf(live));
        size *= mix(points.x > 0.5 ? kept : 1.0, points.y > 0.5 ? kept : 1.0, max(more.x, 0.0));
    }

    vec3 away = eye - place.xyz;
    float far = max(length(away), 1e-3);
    away /= far;
    // Never thinner than a pixel: it would flicker. It gets fainter instead.
    // Seen from the sun, when its shadows are drawn, everything has the same size whatever its distance.
    float pixel = mix(far, 1.0, projection[3][3]) * 2.0 * uScreen.w / abs(projection[1][1]);
    float faint = 1.0, least = pixel * 0.7;
    if (grain.z > 2.5) {                                    // a sharp point is measured on the screen
        size *= points.w * pixel * uScreen.y / 1080.0 / grain.x;
        size *= clamp((tintB.w * 1.05 - hash11(float(i) * 0.731 + 9.7)) * 20.0, 0.0, 1.0);
    }
    else {
        if (size < least && size > 0.0) { faint = (size * size) / (least * least); size = least; }
        faint *= 1.0 - smoothstep(0.12, 0.35, size / far);      // too close to be a grain
    }

    vec3 up = vec3(0.0, 1.0, 0.0), right = normalize(cross(up, away) + vec3(1e-5, 0.0, 0.0));
    up = cross(away, right);
    float half2 = size;
    float quick = length(speed.xyz);
    if (grain.y > 0.0 && quick > 1e-3) {
        vec3 path = speed.xyz / quick;
        vec3 side = cross(path, away);
        if (dot(side, side) > 1e-4) {
            right = normalize(side);
            up = path;
            half2 = size + min(quick * grain.y * 0.5, far * 0.1);       // brushing past the camera, it would cross the whole picture
            faint *= mix(1.0, size / half2, 0.5);
        }
    }
    vec3 p = place.xyz + right * corner.x * size + up * corner.y * half2;
    gl_Position = viewProj * vec4(p, 1.0);
    if (size <= 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);

    int by = int(tintA.w + 0.5);
    vec3 c;
    if (by == 2 && more.x >= 0.0) c = mix(points.x > 0.5 ? live.rgb : texelFetch(colorATex, at, 0).rgb, points.y > 0.5 ? live.rgb : texelFetch(colorBTex, at, 0).rgb, more.x) * more.y;
    else c = mix(tintA.rgb, tintB.rgb, by == 0 ? old : by == 1 ? clamp(quick / more.w, 0.0, 1.0) : luck);
    vColor = vec4(c, tintB.w * faint * seenThrough(place.xyz));
    vCorner = corner;
    vMiddle = place.xyz;
    vRight = right;
    vUp = up;
}
