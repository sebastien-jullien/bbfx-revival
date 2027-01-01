#version 330 core
// The spectrum as it went by: the newest column on the right, low notes on the first line.
uniform sampler2D levelsTex;            // a ring of columns
uniform int newest;
uniform int scale;                      // 0 linear, 1 log, 2 mel
uniform int narrow;                     // 1: low notes squeezed, as before BBFx 3.9
uniform int intensity;                  // 0 linear, 1 log, 2 decibels
uniform int colors;                     // 0 grey, 1 viridis, 2 plasma, 3 magma
out vec4 fragColor;
const vec3 LOW[4] = vec3[4](vec3(0.0), vec3(0.267, 0.005, 0.329), vec3(0.050, 0.030, 0.530), vec3(0.001, 0.001, 0.013));
const vec3 HIGH[4] = vec3[4](vec3(1.0), vec3(0.992, 0.906, 0.144), vec3(0.940, 0.975, 0.131), vec3(0.987, 0.997, 0.749));
float log10(float x) { return log(x) / 2.302585; }
void main() {
    ivec2 size = textureSize(levelsTex, 0), at = ivec2(gl_FragCoord.xy);
    float note = float(at.y) / float(max(size.y - 1, 1));
    // Which note this line shows: low notes take most of the height.
    if (narrow == 1) { if (scale > 0) note = log10(1.0 + 9.0 * note) * (scale == 2 ? 0.91 : 1.0); }
    else if (scale == 1) note = (pow(10.0, note) - 1.0) / 9.0;
    else if (scale == 2) note = (pow(32.5, note) - 1.0) / 31.5;         // 32.5 = 1 + 22050 / 700
    float level = texelFetch(levelsTex, ivec2((newest + 1 + at.x) % size.x, int(round(note * float(size.y - 1)))), 0).r;
    if (intensity == 1) level = log10(1.0 + 9.0 * level);
    else if (intensity == 2) level = clamp((20.0 * log10(max(level, 1e-4)) + 60.0) / 60.0, 0.0, 1.0);
    fragColor = vec4(mix(LOW[colors], HIGH[colors], level), 1.0);
}
