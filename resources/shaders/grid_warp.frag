#version 330 core

// L'image est posée sur une grille souple de 4 x 4 points, que l'on gonfle, tord et fait onduler.

uniform sampler2D tex0;
uniform float time;
uniform float bulge; // def 0.35
uniform float twist; // def 0.0
uniform float ripple; // def 0.0

in  vec2 oUv0;
out vec4 fragColor;

const int N = 4;

/// Endroit de l'image que montre un point de la grille.
vec2 point(int row, int col) {
    vec2 at = vec2(col, row) / float(N - 1) * 2.0 - 1.0;
    float inside = max(1.0 - dot(at, at) * 0.5, 0.0);      // les quatre coins ne bougent pas
    float angle = twist * inside;
    at = mat2(cos(angle), sin(angle), -sin(angle), cos(angle)) * at * (1.0 - bulge * inside);
    at += ripple * inside * vec2(sin(time * 2.0 + float(row) * 1.7), cos(time * 1.6 + float(col) * 1.7));
    return at * 0.5 + 0.5;
}

void main() {
    vec2 cell = clamp(oUv0, 0.0, 1.0) * float(N - 1);
    ivec2 corner = ivec2(min(cell, float(N) - 1.001));
    // Passage adouci d'un point à l'autre : pas de pli aux bords des cases.
    vec2 t = smoothstep(0.0, 1.0, cell - vec2(corner)) * 0.5 + (cell - vec2(corner)) * 0.5;
    vec2 uv = mix(mix(point(corner.y, corner.x),     point(corner.y, corner.x + 1),     t.x),
                  mix(point(corner.y + 1, corner.x), point(corner.y + 1, corner.x + 1), t.x), t.y);
    fragColor = texture(tex0, clamp(uv, 0.0, 1.0));
}
