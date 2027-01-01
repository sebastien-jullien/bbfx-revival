#version 330 core
// Beams as closed cones, all in one call. Only the far side of each is drawn: one point a pixel, even from inside.
#include <show_common.glsl>
#include <scene.glsl>
#include <field.glsl>
uniform int firstLamp;
flat out vec4 vApex;                    // w: from apex to lens
flat out vec4 vWay;                     // w: tangent
flat out vec4 vLight;                   // w: reach
flat out vec4 vRight;                   // w: gobo
flat out vec4 vUp;                      // w: blur
flat out vec4 vMore;                    // softness, shadow, distance of usual brightness, 0
const int SIDES = 12;
void main() {
    int lamp = lampAt(firstLamp + gl_VertexID / (SIDES * 12)), v = gl_VertexID % (SIDES * 12), side = v / 12, k = v % 12;
    vec4 place = fieldAt(lamp), path = fieldAt(lamp + 1), light = fieldAt(lamp + 2), more = fieldAt(lamp + 3);
    vec4 right = fieldAt(lamp + 4), up = fieldAt(lamp + 5), air = fieldAt(lamp + 6);
    vApex = vec4(place.xyz, more.x);
    vWay = vec4(path.xyz, more.z);
    vLight = vec4(light.rgb * air.x, light.w);
    vRight = right;
    vUp = up;
    vMore = vec4(more.y, more.w, air.w, 0.0);
    // Four triangles a side: near cap, two of the wall, far cap. x: which edge of the side, y: 0 axis, 1 rim; z: 0 near, 1 far.
    const ivec3 kPlaces[12] = ivec3[12](ivec3(0, 0, 0), ivec3(1, 1, 0), ivec3(0, 1, 0), ivec3(0, 1, 0), ivec3(1, 1, 0), ivec3(1, 1, 1),
                                        ivec3(0, 1, 0), ivec3(1, 1, 1), ivec3(0, 1, 1), ivec3(0, 0, 1), ivec3(0, 1, 1), ivec3(1, 1, 1));
    ivec3 which = kPlaces[k];
    float turn = float(side + 1 - which.x) * 2.0 * PI / float(SIDES), along = more.x + (which.z == 1 ? light.w * 0.96 : 0.0);
    float wide = float(which.y) * along * more.z / cos(PI / float(SIDES));
    vec3 p = place.xyz + path.xyz * along + (right.xyz * cos(turn) + up.xyz * sin(turn)) * wide;
    gl_Position = uViewProj * vec4(p, 1.0);
    gl_Position.z = 0.0;                // neither near nor far plane cuts it
    if (dot(vLight.rgb, vec3(1.0)) <= 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
}
