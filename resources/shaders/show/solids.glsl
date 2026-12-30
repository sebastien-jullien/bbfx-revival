// Plain solids and how they join, for shapes made by calculation. Each gives the distance to its surface.
float melt(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / max(k, 1e-4); return min(a, b) - h * h * k * 0.25; }
mat2 spun(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }
float boxOf(vec3 p, vec3 b) { vec3 q = abs(p) - b; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0); }
float ringOf(vec3 p, float wide, float thick) { return length(vec2(length(p.xz) - wide, p.y)) - thick; }
