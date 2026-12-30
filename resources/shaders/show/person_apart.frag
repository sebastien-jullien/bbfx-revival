#version 330 core
// How much each point belongs to a person: far from the empty stage, from a colour, light or dark.
uniform sampler2D imageTex;
uniform sampler2D stageTex;
uniform vec2 size;                      // points of the result
uniform vec4 ground;                    // the colour to leave out; 0: learned stage, 1: colour, 2: light parts, 3: dark parts
uniform float limit;
out vec4 fragColor;

// Brightness, then two colours.
vec3 apart(vec3 c) {
    float y = dot(c, vec3(0.299, 0.587, 0.114));
    return vec3(y, (c.b - y) * 0.564, (c.r - y) * 0.713);
}

void main() {
    vec2 at = gl_FragCoord.xy / size;
    vec3 now = texture(imageTex, at).rgb, seen = apart(now);
    int kind = int(ground.w + 0.5);
    float far;
    if (kind == 0) {
        vec4 stage = texture(stageTex, at);
        vec3 empty = apart(stage.rgb), gap = seen - empty;
        // A shadow darkens the stage without colouring it: it counts for less than a person.
        float shade = seen.x / max(empty.x, 0.02), colour = length(gap.yz);
        float shadow = smoothstep(0.45, 0.6, shade) * (1.0 - step(1.0, shade)) * (1.0 - smoothstep(0.01, 0.03, colour));
        far = length(vec2(gap.x * mix(1.0, 0.35, shadow), colour * 2.5)) - 2.0 * stage.a;
    } else if (kind == 1) {
        vec3 left = apart(ground.rgb);
        float strength = max(length(left.yz), 0.05);
        far = length(seen.yz - left.yz) / strength * 0.5;
    } else far = kind == 2 ? seen.x : 1.0 - seen.x;
    float band = kind < 2 ? limit * 0.4 + 0.0005 : 0.05;
    fragColor = vec4(smoothstep(limit - band, limit + band, far));
}
