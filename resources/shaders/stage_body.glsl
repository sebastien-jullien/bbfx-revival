// One piece of a stage light, copied to every light of a node. Models are in metres.
in vec4 vertex;
in vec3 normal;
in vec2 uv0;
in vec4 uv1;                    // place of this copy in the scene
in vec4 uv2;                    // its turn
uniform float metre;            // scene units in a metre

vec3 rotated(vec4 q, vec3 v) { return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v); }
vec3 placed() { return uv1.xyz + rotated(uv2, vertex.xyz * metre); }
