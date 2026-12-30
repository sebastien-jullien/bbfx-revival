#version 330 core
// One stretch of the wall of a tunnel, from a ring to the next; TunnelNode.cpp gives the rings.
in vec4 vertex;                 // place on a section of size 1, share of the way around, 0: near ring, 1: far ring
in vec3 normal;                 // of the section, inwards
in vec4 uv0;                    // grain of the matter along the way: near, far
in vec4 uv1;                    // near ring: place, number along the way
in vec4 uv2;                    // far ring
in vec4 uv3;                    // near ring: turn
in vec4 uv4;                    // far ring
in vec4 uv5;                    // near ring: size, widening across, turn of the section, distance of the other way
in vec4 uv6;                    // far ring
in vec4 uv7;                    // pictures along the way: near, far; how fast the size changes: near, far
uniform mat4 worldViewProj;
uniform mat4 world;
uniform vec4 wallTurn;          // turn of the section over a unit of length
out vec3 vPlace;
out vec3 vOwn;
out vec3 vNormal;
out vec2 vUv;
out vec3 vWall;                 // share of the way around, pictures along, rings along
out vec4 vCross;                // place in the plane of the ring, distance of the other way, size
out vec2 vSpin;                 // turn of the section

vec3 rotated(vec4 q, vec3 v) { return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v); }

void main() {
    bool far = vertex.w > 0.5;
    vec4 place = far ? uv2 : uv1, q = far ? uv4 : uv3, shape = far ? uv6 : uv5;
    float c = cos(shape.z), s = sin(shape.z);
    mat2 spin = mat2(c, s, -s, c);
    vec2 flatOne = spin * vertex.xy * shape.x, n = spin * normal.xy;
    n = normalize(vec2(n.x / shape.y, n.y));
    vec2 along = flatOne / shape.x * (far ? uv7.w : uv7.z) + wallTurn.x * vec2(-flatOne.y, flatOne.x);
    vec3 at = place.xyz + rotated(q, vec3(flatOne.x * shape.y, flatOne.y, 0.0));
    gl_Position = worldViewProj * vec4(at, 1.0);
    vPlace = (world * vec4(at, 1.0)).xyz;
    vNormal = mat3(world) * rotated(q, vec3(n, dot(n, along)));
    vOwn = vec3(flatOne, far ? uv0.y : uv0.x);
    vWall = vec3(vertex.z, far ? uv7.y : uv7.x, place.w);
    vUv = vWall.xy;
    vCross = vec4(flatOne, shape.w, shape.x);
    vSpin = vec2(c, s);
}
