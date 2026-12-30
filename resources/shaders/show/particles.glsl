// What the step and the drawing of the particles share.

// The place each particle holds on the linked picture: always the same, spread evenly.
vec2 onPicture(uint i) { return vec2((uvec2(i) * uvec2(3242174889u, 2447445414u)) >> uvec2(8u)) / 16777216.0; }

float lightOf(vec4 c) { return dot(c.rgb, vec3(0.299, 0.587, 0.114)) * c.a; }
