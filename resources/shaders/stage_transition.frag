#version 330 core
// When a transition shows only one of the two scenes, the other is not drawn: StudioEngine::updateRenderTarget says when.
// From one scene to the next. `part` goes from 0 to 1, `beats` counts the beats since the start.
uniform sampler2D leavingTex;
uniform sampler2D comingTex;
uniform sampler2D maskTex;
uniform float part;
uniform float kind;     // cut, crossfade, black, flash, wipe, zoom, glitch, mask
uniform float beats;
uniform float aspect;
in vec2 oUv0;
out vec4 fragColor;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
vec3 leaving(vec2 uv) { return texture(leavingTex, clamp(uv, 0.0, 1.0)).rgb; }
vec3 coming(vec2 uv) { return texture(comingTex, clamp(uv, 0.0, 1.0)).rgb; }

void main() {
    vec2 uv = oUv0;
    float eased = smoothstep(0.0, 1.0, part);
    int which = int(kind + 0.5);
    vec3 color = coming(uv);

    if (which == 1) {                                   // crossfade
        color = mix(leaving(uv), color, eased);
    } else if (which == 2) {                            // black
        color = part < 0.5 ? leaving(uv) * (1.0 - smoothstep(0.0, 0.5, part)) : color * smoothstep(0.5, 1.0, part);
    } else if (which == 3) {                            // flash: full white on the beat, then the new scene
        float white = pow(1.0 - part, 2.0);
        color = color * (1.0 + 2.0 * white) + white;
    } else if (which == 4) {                            // wipe, with a bright edge
        float line = (uv.x + (uv.y - 0.5) * 0.35 + 0.175) / 1.35;
        float edge = line - part * 1.04 + 0.02;
        color = mix(color, leaving(uv), smoothstep(-0.002, 0.002, edge));
        color += vec3(0.9, 0.95, 1.0) * exp(-abs(edge) * 90.0) * (1.0 - abs(part * 2.0 - 1.0));
    } else if (which == 5) {                            // zoom through the leaving scene
        vec2 c = uv - 0.5;
        float push = part * part;
        vec3 old = vec3(0.0), fresh = vec3(0.0);
        for (int i = 0; i < 12; ++i) {
            float k = float(i) / 11.0;
            old += leaving(0.5 + c / (1.0 + push * (2.5 + k * 1.2)));
            fresh += coming(0.5 + c * (1.0 + (1.0 - eased) * (0.9 + k * 0.35)) / 1.0);
        }
        color = mix(old, fresh, smoothstep(0.35, 0.75, part)) / 12.0;
        color *= 1.0 + 0.6 * exp(-49.0 * (part - 0.55) * (part - 0.55));
    } else if (which == 6) {                            // glitch
        float force = 1.0 - abs(part * 2.0 - 1.0);
        float tick = floor(beats * 8.0) + floor(part * 24.0);
        float band = floor(uv.y * (12.0 + 30.0 * hash(vec2(tick, 3.0))));
        float shift = (hash(vec2(band, tick)) - 0.5) * 0.35 * force * step(0.45, hash(vec2(tick, band * 1.7)));
        vec2 cell = floor(uv * vec2(24.0 * aspect, 24.0)) + tick;
        bool fresh = hash(cell * 0.37 + band) < part;
        vec2 p = vec2(fract(uv.x + shift), uv.y);
        float split = 0.012 * force * (0.3 + hash(vec2(tick, 9.0)));
        vec3 a = vec3(leaving(p + vec2(split, 0)).r, leaving(p).g, leaving(p - vec2(split, 0)).b);
        vec3 b = vec3(coming(p + vec2(split, 0)).r, coming(p).g, coming(p - vec2(split, 0)).b);
        color = fresh ? b : a;
        color += 0.25 * force * step(0.985, hash(vec2(band, tick * 2.1)));
    } else if (which == 7) {                            // mask: dark parts of the image open first
        float shape = dot(texture(maskTex, uv).rgb, vec3(0.299, 0.587, 0.114));
        float open = smoothstep(shape - 0.06, shape + 0.06, part * 1.12 - 0.06);
        color = mix(leaving(uv), color, open);
        color += vec3(1.0, 0.8, 0.5) * open * (1.0 - open) * 1.2;
    }
    fragColor = vec4(color, 1.0);
}
