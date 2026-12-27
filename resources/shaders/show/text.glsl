// One letter of a text: how it comes in and how it moves. Units: the height of a capital.
in vec4 vertex;
in vec3 normal;
in vec2 uv0;
in vec4 uv1;                    // middle of the letter, rank from 0 to 1, chance
uniform vec4 coming;            // part that has appeared, entrance, burst, width of the text
uniform vec4 moving;            // wave, its phase, sway, sound
uniform float glowing;

mat3 turnAround(vec3 axis, float angle) {
    float c = cos(angle), s = sin(angle), k = 1.0 - c;
    return mat3(c + axis.x * axis.x * k, axis.y * axis.x * k + axis.z * s, axis.z * axis.x * k - axis.y * s,
                axis.x * axis.y * k - axis.z * s, c + axis.y * axis.y * k, axis.z * axis.y * k + axis.x * s,
                axis.x * axis.z * k + axis.y * s, axis.y * axis.z * k - axis.x * s, c + axis.z * axis.z * k);
}

void placeLetter(out vec3 at, out vec3 direction) {
    float rank = uv1.z, chance = uv1.w;
    float t = clamp(coming.x * 2.0 - rank, 0.0, 1.0);
    if (coming.x >= 1.0) t = 1.0;
    // Overshoots a little, then settles.
    float s = 1.0 - t, arrived = 1.0 - s * s * (1.0 + 2.2 * t) * step(t, 0.9999);
    vec3 middle = vec3(uv1.xy, 0.0), p = vertex.xyz - middle, n = normal;
    vec3 way = hash31(chance * 733.0 + 1.0) - 0.5;
    int kind = int(coming.y + 0.5);
    float size = t > 0.0 ? 1.0 : 0.0;
    mat3 turn = mat3(1.0);
    if (kind == 0) { middle.y -= (1.0 - arrived) * 2.2; turn = turnAround(vec3(1, 0, 0), (1.0 - arrived) * -1.4); size *= smoothstep(0.0, 0.25, t); }
    else if (kind == 1) { middle.y += (1.0 - arrived) * 4.0; size *= smoothstep(0.0, 0.1, t); }
    else if (kind == 2) size *= max(arrived, 0.0);
    else if (kind == 3) { turn = turnAround(vec3(0, 1, 0), (1.0 - arrived) * 6.2831853); size *= smoothstep(0.0, 0.5, t); }
    else if (kind == 4) { middle += way * vec3(12.0, 8.0, 20.0) * (1.0 - arrived); turn = turnAround(normalize(way + 1e-3), (1.0 - arrived) * 7.0); }

    float phase = 2.0 * PI * (rank * 1.5 - moving.y);
    middle.y += sin(phase) * moving.x * 0.5;
    turn = turn * turnAround(vec3(0, 1, 0), sin(phase + 1.0) * moving.z);
    float heard = soundBand(rank * 0.85) * moving.w;
    size *= 1.0 + heard * 0.6;
    middle.y += heard * 0.3;
    if (coming.z != 0.0) {
        vec3 out3 = normalize(vec3(uv1.x / max(coming.w, 1e-3) * 2.0, uv1.y, 0.0) + way * vec3(0.8, 1.6, 2.4) + vec3(1e-3));
        middle += out3 * coming.z * (0.5 + chance);
        turn = turn * turnAround(normalize(way + 1e-3), coming.z * (0.4 + chance));
    }
    at = middle + turn * (p * size);
    direction = turn * n;
}
