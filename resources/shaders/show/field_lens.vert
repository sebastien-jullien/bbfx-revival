#version 330 core
// What shines on the fixtures themselves: the lens of each beam, each cell of a panel, and the dazzle around them.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
uniform sampler2D depthTex;
uniform int firstLamp;
uniform int cells;                      // 0: one lens a lamp; otherwise the cells of the lamp `firstLamp`
uniform int dazzle;                     // 0: the lens, 1: its dazzle, 2: one dazzle for the whole panel
uniform float floorAt;
out vec2 vCorner;
flat out vec4 vColor;                   // w: part of the picture's height the dazzle spreads over, or 1 / width of the lens in pixels
flat out vec4 vPlace;                   // distance, how much nearer a thing must be to hide it, how much it faces us, width of a pixel there

/// Distance of the solid thing seen at a place of the picture.
float solidAt(vec2 at) {
    float depth = textureLod(depthTex, at, 0.0).r;
    if (depth >= 1.0) return 1.0e6;
    vec4 p = uInvViewProj * vec4(at * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    return length(p.xyz / p.w - uEye.xyz);
}
void main() {
    const vec2 kCorners[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));
    int i = gl_VertexID / 6, lamp = lampAt(cells > 0 ? firstLamp : firstLamp + i);
    vec2 corner = kCorners[gl_VertexID % 6];
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    vCorner = corner; vColor = vec4(0.0); vPlace = vec4(0.0);
    vec4 place = fieldAt(lamp), path = fieldAt(lamp + 1), third = fieldAt(lamp + 2), more = fieldAt(lamp + 3), right = fieldAt(lamp + 4), up = fieldAt(lamp + 5);
    vec3 centre = place.xyz + path.xyz * more.x, light, across, high;
    float size, tangent;
    vec2 span = vec2(0.0);                // half the panel, a little inside its rim
    if (cells > 0) {
        float stepX = 1.0 / length(right.xyz), stepY = 1.0 / length(up.xyz), cell = sqrt(stepX * stepY);
        across = right.xyz * stepX;
        high = up.xyz * stepY;
        size = third.y * cell;
        tangent = third.z * cell;
        span = (more.yz - 1.0) * 0.45 * vec2(stepX, stepY);
        vec4 rest = fieldAt(lamp + 7);
        ivec2 grid = ivec2(more.yz);
        if (dazzle == 2) { vec2 last = vec2(grid - 1) * stepsOf(right.xyz, up.xyz); light = cellsBlurred(fieldAt(lamp + 6), rest, last, last * 0.5, 32.0) * forceOf(rest) * 2144.66; }
        else {
            light = fieldAt(int(rest.w) + i).rgb;
            centre += across * stepX * (float(i % grid.x) - float(grid.x - 1) * 0.5) + high * stepY * (float(i / grid.x) - float(grid.y - 1) * 0.5);
        }
        light *= 0.55;
    } else {
        vec4 air = fieldAt(lamp + 6);
        light = third.rgb * air.z;
        size = air.y;
        tangent = more.z;
        across = right.xyz;
        high = up.xyz;
    }
    float bright = luma(light);
    if (bright < 2e-4 || centre.y < floorAt) return;
    // The eye flattens what is strong: a powerful lamp is brighter, not burnt all white.
    float held = pow(bright, -0.45);
    light *= held;
    bright *= held;
    vec3 away = uEye.xyz - centre;
    float far = max(length(away), 1e-3), facing = dot(away, path.xyz) / far;
    if (facing <= 0.01) return;
    away /= far;
    vec4 seen_ = uViewProj * vec4(centre, 1.0);
    if (seen_.w <= 0.05) return;
    // In its beam a lens blinds; from the side it only glows.
    float turned_ = acos(clamp(facing, 0.0, 1.0)) / max(atan(tangent), 0.045), pixel = uFieldMore.z * far;
    float straight = exp(-turned_ * turned_ * 1.4) + 0.05 * exp(-turned_ * 0.6);
    float power = 1.6 * sqrt(facing) + 46.0 * straight;
    float hides = max(0.5 * size, 0.6);
    if (dazzle == 0) {
        float wide = max(size, 0.75 * pixel), faint = size * size / (wide * wide);
        // Too small to have a shape: a dot facing us.
        float dot_ = smoothstep(3.0, 1.5, size / pixel);
        vec3 side = normalize(cross(vec3(0.0, 1.0, 1e-4), away));
        across = normalize(mix(across, side, dot_));
        high = normalize(mix(high, cross(away, side), dot_));
        float margin = 1.0 + pixel / wide;
        vCorner = corner * margin;
        vColor = vec4(light * power * faint * mix(1.0, facing, dot_), pixel / wide);
        vPlace = vec4(far, hides, facing, dot_);
        gl_Position = uViewProj * vec4(centre + (across * corner.x + high * corner.y) * wide * margin, 1.0);
        gl_Position.z = 0.0;
        return;
    }
    // The dazzle belongs to the eye: it is measured on the picture. What hides the lens hides it, little by little.
    vec2 at = seen_.xy / seen_.w * 0.5 + 0.5;
    if (dazzle < 2 && (any(lessThan(at, vec2(-0.05))) || any(greaterThan(at, vec2(1.05))))) return;
    float open = 0.0, ring = clamp(size / (pixel * uScreen.y), 1.5 * uScreen.w, 0.02);
    for (int k = 0; dazzle < 2 && k < 5; ++k) {
        float a = float(k) * 1.5707963 + 0.6;
        vec2 tap = at + (k == 4 ? vec2(0.0) : vec2(cos(a) * uScreen.y * uScreen.z, sin(a)) * ring * 0.7);
        if (solidAt(clamp(tap, 0.001, 0.999)) > far - hides) open += 0.2;
    }
    if (dazzle == 2) {
        // Someone in front of a panel hides a part of it: the dazzle comes from what still shows.
        vec2 sum = vec2(0.0);
        for (int k = 0; k < 25; ++k) {
            vec3 spot = centre + across * span.x * (float(k % 5) * 0.5 - 1.0) + high * span.y * (float(k / 5) * 0.5 - 1.0);
            vec4 q = uViewProj * vec4(spot, 1.0);
            if (q.w <= 0.05) continue;
            vec2 tap = q.xy / q.w * 0.5 + 0.5;
            if (any(lessThan(tap, vec2(0.0))) || any(greaterThan(tap, vec2(1.0))) || solidAt(tap) <= length(uEye.xyz - spot) - hides) continue;
            open += 0.04;
            sum += tap * 0.04;
        }
        if (open <= 0.0) return;
        at = sum / open;
    }
    float energy = bright * power * facing * size * size / (far * far) * open, k = 0.02;
    float wide = min(sqrt(k * energy / 0.006), dazzle == 2 ? 0.45 : cells > 0 ? 0.045 : 0.3);
    if (wide < 2.0 * uScreen.w) return;
    vColor = vec4(light / bright * k * energy, wide);
    vPlace = vec4(far, hides, facing, max((dazzle == 2 ? length(vec2(more.yz)) * size / third.y * 0.35 : size) / far * 0.5, uScreen.w));
    gl_Position = vec4((at * 2.0 - 1.0 + corner * wide * 2.0 * vec2(uScreen.y * uScreen.z, 1.0)), 0.0, 1.0);
}
