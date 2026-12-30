// What the passes of the fluid share. Speeds are in heights of the picture per second, y down, like the rows of a picture.
uniform vec4 grid;                      // size of a cell of the speeds, across and down; width over height; borders: 0 closed, 1 open, 2 endless
uniform sampler2D solidTex;             // what the fluid goes round

float solidAt(vec2 at) { return textureLod(solidTex, at, 0.0).r; }
vec2 toPicture(vec2 way) { return vec2(way.x / grid.z, way.y); }
bool outside(vec2 at) { return any(lessThan(at, vec2(0.0))) || any(greaterThan(at, vec2(1.0))); }
// A number the card could not compute never comes back in.
float sane(float v, float most) { return v > -most ? min(v, most) : v <= -most ? -most : 0.0; }
vec2 sane(vec2 v, float most) { return vec2(sane(v.x, most), sane(v.y, most)); }
vec4 sane(vec4 v, float most) { return vec4(sane(v.xy, most), sane(v.zw, most)); }
// The nearest number a texture of 16 bits holds. Some cards cut what does not fit: sixty times per second, the ink would melt away.
vec4 grainOf(vec4 v) { return exp2(max(floor(log2(max(abs(v), vec4(1e-8)))), vec4(-14.0)) - 10.0); }
vec4 held(vec4 v) {
    vec4 grain = grainOf(v);
    return round(v / grain) * grain;
}
// The same, where `chance` (0 to 1, not included) picks one of the two nearest numbers: a change too small for one point still counts over all of them.
vec4 held(vec4 v, float chance) {
    vec4 grain = grainOf(v);
    return floor(v / grain + chance) * grain;
}
