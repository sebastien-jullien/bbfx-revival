// One copy of a swarm: where it stands, how it moves, what colour it takes.
in vec4 vertex;
in vec3 normal;
in vec2 uv0;
in vec4 uv1;                    // first layout: place, rank from 0 to 1
in vec4 uv2;                    // first layout: turn
in vec4 uv3;                    // second layout: place
in vec4 uv4;                    // second layout: turn
in vec4 uv5;                    // place in the picture across and down, distance from the centre, chance
uniform vec4 body;              // centre of the model, 1 / size
uniform vec4 copySize;          // width, height, half height of the model, chance in size
uniform vec4 copyTurn;          // turn of every copy
uniform vec4 stage;             // passage to the second layout, copies that have appeared, burst, order
uniform vec4 sway;              // sound, wave, noise, what they move: 0 height, 1 lift, 2 size
uniform vec4 wave;              // repeats, phase, size of the noise, its own time
uniform vec4 spinning;          // turns, offset between copies, sound turns, 1: around the front
uniform vec4 tintA;             // first colour, w: 0 by order, 1 by movement
uniform vec4 tintB;             // second colour, w: light added by the movement
uniform vec4 extent;            // size of the layout, light of the copies, 1: the movement lights their tips only, half height of the model

vec3 rotated(vec4 q, vec3 v) { return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v); }
float ease(float t) { t = clamp(t, 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }

float orderOf() {
    int which = int(stage.w + 0.5);
    return which == 0 ? uv5.x : which == 1 ? uv5.y : which == 2 ? uv5.z : which == 3 ? uv1.w : uv5.w;
}

vec2 tip = vec2(0.0);           // light of the tip, height along the copy from 0 to 1
void placeCopy(out vec3 at, out vec3 direction, out vec3 own, out vec4 tint) {
    float order = orderOf(), chance = uv5.w;
    // Every copy leaves a little after the one before.
    float passage = ease(stage.x * 1.6 - 0.6 * uv5.z);
    vec3 place = mix(uv1.xyz, uv3.xyz, passage);
    vec4 q = normalize(mix(uv2, dot(uv2, uv4) < 0.0 ? -uv4 : uv4, passage));

    float heard = soundBand(order) * sway.x;
    float rolling = (0.5 + 0.5 * sin(2.0 * PI * (order * wave.x - wave.y))) * sway.y;
    float drift = softNoise(place / max(wave.z, 1e-3) + vec3(0.0, wave.w, 0.0)) * sway.z;
    float move = heard + rolling + drift;

    float shown = ease((stage.y * 1.25 - uv1.w) * 5.0);
    vec3 size = copySize.xyx * mix(1.0, 0.4 + 1.2 * chance, copySize.w) * shown;
    int act = int(sway.w + 0.5);
    vec3 p = (vertex.xyz - body.xyz) * body.w, n = normal;
    float lift = 0.0;
    if (act == 0) { size.y *= 1.0 + move; p.y += copySize.z; }          // grows from its foot
    else if (act == 1) lift = move * extent.x * 0.1;
    else size *= 1.0 + move;
    own = p * size;
    vec3 v = own;
    n = n / max(size, vec3(1e-4));

    float angle = 2.0 * PI * (spinning.x + spinning.y * order + spinning.z * heard);
    if (angle != 0.0) {
        float c = cos(angle), s = sin(angle);
        if (spinning.w > 0.5) { v.xy = mat2(c, -s, s, c) * v.xy; n.xy = mat2(c, -s, s, c) * n.xy; }
        else { v.xz = mat2(c, -s, s, c) * v.xz; n.xz = mat2(c, -s, s, c) * n.xz; }
    }
    v = rotated(q, rotated(copyTurn, v));
    n = rotated(q, rotated(copyTurn, n));
    vec3 up = rotated(q, vec3(0.0, 1.0, 0.0));
    if (stage.z != 0.0) {
        vec3 out3 = normalize(place + (hash31(chance * 977.0) - 0.5) * extent.x * 0.6 + vec3(0.0, 1e-3, 0.0));
        place += out3 * stage.z * (0.35 + chance);
        float tumble = stage.z * 0.05 * (chance - 0.5) * 6.0;
        float c = cos(tumble), s = sin(tumble);
        v.xy = mat2(c, -s, s, c) * v.xy;
        n.xy = mat2(c, -s, s, c) * n.xy;
    }
    at = place + up * lift + v;
    direction = n;
    float share = clamp(move / max(sway.x + sway.y + sway.z, 1e-3), 0.0, 1.0);        // of all it could move
    float lit = tintB.w * share * share;
    if (extent.z > 0.5) tip = vec2(lit, clamp(0.5 + (vertex.y - body.y) * body.w * 0.5 / max(extent.w, 1e-3), 0.0, 1.0));
    tint = vec4(mix(tintA.rgb, tintB.rgb, tintA.w < 0.5 ? order : share), extent.y + (extent.z > 0.5 ? 0.0 : lit));
}
