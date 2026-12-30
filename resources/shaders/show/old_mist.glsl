// The mist of the classic rendering: there, each surface veils itself.
uniform vec4 mist;                      // 0 none, 1 exp, 2 exp2, 3 linear; density, start, end
uniform vec4 mistColor;
float seenInMist(float distance) {
    if (mist.x < 0.5) return 1.0;
    if (mist.x > 2.5) return clamp((mist.w - distance) / max(mist.w - mist.z, 1e-3), 0.0, 1.0);
    float thick = distance * mist.y;
    return exp(-(mist.x > 1.5 ? thick * thick : thick));
}
