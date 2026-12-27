#version 330 core
// L'image imprimée : quelques tons francs, des points de trame dans les demi-teintes, un trait noir aux contours.
uniform sampler2D tex0;
uniform float dot_size;     // def 7.0
uniform float angle;        // def 28.0
uniform float levels;       // def 4.0
uniform float ink;          // def 1.0
uniform float paper;        // def 0.0

in vec2 oUv0;
out vec4 fragColor;

float light(vec2 uv) { return dot(texture(tex0, uv).rgb, vec3(0.299, 0.587, 0.114)); }

void main() {
    vec2 size = vec2(textureSize(tex0, 0)), unit = size.y / 1080.0 / size;     // la même trame à toutes les tailles
    float a = radians(angle), c = cos(a), s = sin(a), wide = max(dot_size, 1.5);
    mat2 turn = mat2(c, s, -s, c);
    vec2 cell = turn * (oUv0 / unit) / wide;
    vec2 middle = transpose(turn) * (floor(cell) + 0.5) * wide * unit, near4 = unit * wide * 0.3;
    vec3 seen = 0.25 * (texture(tex0, middle + near4).rgb + texture(tex0, middle - near4).rgb
        + texture(tex0, middle + near4 * vec2(1, -1)).rgb + texture(tex0, middle - near4 * vec2(1, -1)).rgb);     // the grain of the film does not print
    float tone = pow(clamp(dot(seen, vec3(0.299, 0.587, 0.114)) * 1.06 - 0.03, 0.0, 1.0), 0.7);

    // La couleur garde sa teinte, sa force prend quelques valeurs seulement.
    float steps = max(levels, 2.0), low = floor(tone * steps) / steps, high = min(low + 1.0 / steps, 1.0);
    float between = (tone - low) * steps, far = length(fract(cell) - 0.5), soft = fwidth(far) + 1e-3;
    float spot = 1.0 - smoothstep(-soft, soft, far - sqrt(between) * 0.72);
    vec3 hue = seen / max(max(seen.r, max(seen.g, seen.b)), 0.02);
    hue = mix(vec3(dot(hue, vec3(0.333))), hue, 1.25);
    vec3 color = clamp(hue, 0.0, 1.0) * mix(low, high, spot);

    // Le papier paraît là où l'image est sombre.
    vec3 sheet = vec3(0.96, 0.93, 0.85) * paper;
    color = max(color, sheet * (1.0 - smoothstep(0.02, 0.16, tone)) * (0.8 + 0.2 * spot));

    vec2 e = unit * 1.4;
    float gx = light(oUv0 + vec2(e.x, 0.0)) - light(oUv0 - vec2(e.x, 0.0)), gy = light(oUv0 + vec2(0.0, e.y)) - light(oUv0 - vec2(0.0, e.y));
    float line = smoothstep(0.07, 0.2, length(vec2(gx, gy)));
    fragColor = vec4(color * (1.0 - line * clamp(ink, 0.0, 1.0)), 1.0);
}
