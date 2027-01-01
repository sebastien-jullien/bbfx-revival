#version 330 core
// A picture brought down to one point per lamp cell: each point is the mean of what it covers.
uniform sampler2D pictureTex;
uniform vec4 cells;                     // points across, down; reads across, down in each
uniform float see_through;              // 1: the picture has clear parts
in vec2 uv;
out vec4 fragColor;
void main() {
    vec2 cell = 1.0 / cells.xy, corner = floor(uv * cells.xy) * cell;
    vec4 sum = vec4(0.0);
    for (int y = 0; y < int(cells.w); ++y)
        for (int x = 0; x < int(cells.z); ++x) {
            vec4 c = textureLod(pictureTex, corner + (vec2(x, y) + 0.5) / cells.zw * cell, 0.0);
            c = vec4(clamp(c.rgb, 0.0, 1.0), see_through > 0.5 ? clamp(c.a, 0.0, 1.0) : 1.0);
            sum += vec4(c.rgb * c.a, c.a);
        }
    fragColor = sum / (cells.z * cells.w);
}
