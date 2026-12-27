#version 330 core
// One colour, or that colour on black: checks, ramps, stripes.
uniform vec4 color;
uniform int pattern;                    // 0 plain, 1 checks, 2 ramp across, 3 ramp down, 4 stripes across, 5 stripes down
uniform float size;
out vec4 fragColor;
void main() {
    ivec2 at = ivec2(gl_FragCoord.xy), cell = at / 32;
    float lit = 1.0;
    if (pattern == 1) lit = float(1 - ((cell.x + cell.y) & 1));
    else if (pattern == 2) lit = float(at.x) / (size - 1.0);
    else if (pattern == 3) lit = float(at.y) / (size - 1.0);
    else if (pattern == 4) lit = float(1 - (cell.y & 1));
    else if (pattern == 5) lit = float(1 - (cell.x & 1));
    fragColor = vec4(color.rgb * lit, color.a);
}
