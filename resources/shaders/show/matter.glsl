// Matters drawn by calculation, from the place of the point in its object: no picture to stretch.
// height: relief, tone: darker or lighter, rough: added roughness, alt: part of the second colour.
struct Matter { float height, tone, rough, alt, glow; };

float cell3(vec3 p, out float edge) {
    vec3 i = floor(p), f = fract(p);
    float near = 9.0, second = 9.0;
    for (int z = -1; z <= 1; ++z) for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) {
        vec3 c = vec3(x, y, z);
        float d = length(c + hash33(i + c) - f);
        if (d < near) { second = near; near = d; } else if (d < second) second = d;
    }
    edge = second - near;
    return near;
}

// A pattern finer than the pixels would sparkle: it melts into its middle value before that.
float pixelOf(vec3 p) { return max(length(dFdx(p)), length(dFdy(p))); }
float grain(vec3 p, float pixel) { return pixel >= 0.6 ? 0.5 : mix(softNoise(p), 0.5, smoothstep(0.25, 0.6, pixel)); }
float grains(vec3 p, float pixel) {
    float sum = 0.0, part = 0.5;
    for (int i = 0; i < 4; ++i) { sum += part * grain(p, pixel); p = p * 2.03 + 11.7; pixel *= 2.03; part *= 0.5; }
    return sum / 0.9375;
}

Matter matterAt(int which, vec3 p, vec3 n) {
    Matter m = Matter(0.0, 1.0, 0.0, 0.0, 0.0);
    float pixel = pixelOf(p);
    if (which == 1) {                       // cast or worn: broad stains, fine grain
        float broad = grains(p * 0.7, pixel * 0.7), fine = grain(p * 9.0, pixel * 9.0);
        m.height = broad * 0.5 + fine * 0.12; m.tone = 0.82 + 0.36 * broad; m.rough = (broad - 0.5) * 0.35; m.alt = smoothstep(0.42, 0.58, broad);
    } else if (which == 2) {                // brushed: long hair-thin scratches
        float across = max(length(vec2(dFdx(p.y), dFdy(p.y))), length(vec2(dFdx(p.z), dFdy(p.z))));
        float s = grain(vec3(p.x * 0.4, p.yz * 22.0), across * 22.0) * 0.4 + grain(vec3(p.x * 0.8, p.yz * 60.0), across * 60.0) * 0.35 + grain(vec3(p.x * 0.5, p.yz * 140.0), across * 140.0) * 0.25;
        m.height = s * 0.006; m.tone = 0.86 + 0.28 * s; m.rough = (s - 0.5) * 0.35;
    } else if (which == 3) {                // marble: veins
        float twist = fbm(p * 0.9) * 5.0, vein = 1.0 - abs(sin(p.x * 0.8 + p.y * 0.5 + twist));
        float thin = pow(vein, 9.0) + 0.45 * pow(1.0 - abs(sin(p.y * 1.7 - p.z * 0.9 + twist * 1.4)), 14.0);
        m.alt = clamp(thin, 0.0, 1.0); m.tone = 0.93 + 0.1 * grains(p * 2.0, pixel * 2.0); m.rough = thin * 0.08;
    } else if (which == 4) {                // rock: cracks and chips
        float edge, d = cell3(p * 0.9 + fbm(p * 2.0) * 0.6, edge), fine = grains(p * 5.0, pixel * 5.0);
        m.height = smoothstep(0.0, 0.18, edge) * 0.8 + fine * 0.45; m.tone = 0.55 + 0.6 * fine * smoothstep(0.0, 0.2, edge); m.rough = (fine - 0.5) * 0.2; m.alt = 1.0 - smoothstep(0.0, 0.05, edge);
    } else if (which == 5) {                // carbon weave
        vec2 q = (abs(n.y) > 0.6 ? p.xz : abs(n.x) > 0.6 ? p.zy : p.xy) * 3.0;
        vec2 c = floor(q), f = fract(q);
        bool flip = mod(c.x + c.y, 2.0) > 0.5;
        float across = flip ? f.x : f.y;
        m.height = sin(across * PI) * 0.25; m.tone = flip ? 0.75 : 1.25; m.rough = flip ? 0.1 : -0.05;
    } else if (which == 6) {                // wet floor: puddles between dry patches
        float wet = smoothstep(0.42, 0.62, fbm(p * 0.35 + 3.0));
        float fine = grains(p * 6.0, pixel * 6.0);
        m.height = fine * 0.35 * (1.0 - wet); m.tone = mix(1.0, 0.45, wet) * (0.8 + 0.4 * fine); m.rough = -0.9 * wet; m.alt = wet;
    } else if (which == 7) {                // plates: panels with joints and rivets
        vec2 q = (abs(n.y) > 0.6 ? p.xz : abs(n.x) > 0.6 ? p.zy : p.xy) * 0.5;
        q.x += 0.5 * mod(floor(q.y), 2.0);
        vec2 f = fract(q), c = floor(q), d = min(f, 1.0 - f);
        float joint = smoothstep(0.0, 0.03, min(d.x, d.y)), rivet = 1.0 - smoothstep(0.02, 0.035, length(d - 0.09));
        m.height = joint * 0.5 + rivet * 0.3; m.tone = 0.8 + 0.4 * hash12(c); m.rough = (hash12(c + 7.0) - 0.5) * 0.3; m.alt = 1.0 - joint;
    } else if (which == 8) {                // embers: a crust over a burning heart
        float edge, d = cell3(p * 0.8 + fbm(p + uTime.x * 0.05) * 0.9, edge);
        m.height = smoothstep(0.0, 0.3, edge); m.tone = 0.6 + 0.4 * fbm(p * 4.0);
        m.glow = (1.0 - smoothstep(0.0, 0.16, edge)) * (0.7 + 0.6 * softNoise(p * 1.5 + uTime.x * 0.4));
    } else if (which == 9) {                // circuits: lines of light on right angles
        vec2 q = (abs(n.y) > 0.6 ? p.xz : abs(n.x) > 0.6 ? p.zy : p.xy) * 1.2;
        vec2 c = floor(q), f = fract(q) - 0.5;
        float r = hash12(c), line = r < 0.5 ? abs(f.x) : abs(f.y);
        float on = 1.0 - smoothstep(0.03, 0.05, line), node = 1.0 - smoothstep(0.1, 0.13, length(f));
        float run = fract((r < 0.5 ? q.y : q.x) * 0.25 - uTime.y * 0.25 + hash12(c.yx) );
        m.glow = max(on * step(0.35, hash12(c + 3.0)), node * step(0.8, hash12(c + 5.0))) * (0.15 + pow(1.0 - run, 6.0) * 2.0); m.height = -max(on, node) * 0.15;
    } else if (which == 10) {               // hammered
        float edge, d = cell3(p * 1.6, edge);
        m.height = d * 0.8; m.tone = 0.9 + 0.15 * d;
    } else if (which == 11) {               // lit bands: neon stripes climbing with the beat
        float band = fract(p.y * 0.35 - uTime.y * 0.25);
        m.glow = smoothstep(0.42, 0.46, band) * (1.0 - smoothstep(0.54, 0.58, band)); m.tone = 1.0;
    } else if (which == 12) {               // frost
        float broad = grains(p * 1.1, pixel * 1.1), fine = grain(p * 20.0, pixel * 20.0), f = smoothstep(0.35, 0.75, broad);
        m.height = broad * 0.12 + fine * 0.01 * f; m.rough = f * 0.4 + 0.1 * fine; m.tone = 0.85 + 0.35 * f; m.alt = f;
    } else if (which == 13) {               // a building at night: windows, some lit, some whole floors
        vec2 q = abs(n.x) > 0.6 ? p.zy : p.xy, c = floor(q), f = abs(fract(q) - 0.5), wide = max(fwidth(q), vec2(1e-4));
        vec2 in2 = 1.0 - smoothstep(vec2(0.36, 0.3) - wide, vec2(0.36, 0.3) + wide, f);
        float pane = in2.x * in2.y * (1.0 - smoothstep(0.5, 0.8, abs(n.y))), r = hash12(c), away = smoothstep(0.4, 1.2, max(wide.x, wide.y));
        float on = step(0.6, r) * (0.25 + 1.5 * hash12(c + 9.0)) + step(0.93, hash12(vec2(c.y, 3.0))) * 0.7;
        m.glow = mix(pane * on, 0.17 * (1.0 - smoothstep(0.5, 0.8, abs(n.y))), away);
        m.tone = 1.0 - 0.5 * pane * (1.0 - away); m.rough = -0.4 * pane * (1.0 - away);
    } else if (which == 14) {               // rust: flaking patches eating into worn iron
        float broad = grains(p * 0.8, pixel * 0.8), fine = grains(p * 6.0 + 5.0, pixel * 6.0), dust = grain(p * 26.0, pixel * 26.0);
        float eaten = smoothstep(0.42, 0.60, broad + (fine - 0.5) * 0.55);
        m.alt = eaten; m.tone = mix(0.75 + 0.4 * fine, 0.05 + 1.5 * fine * fine + 0.5 * broad + 0.5 * (dust - 0.5), eaten);
        m.height = eaten * (0.012 + 0.07 * fine) + dust * 0.012 * eaten; m.rough = mix((fine - 0.5) * 0.25, 0.4, eaten);
    }
    return m;
}
