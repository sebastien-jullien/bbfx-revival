#version 330 core
// A world fills the picture: one triangle, no buffer. The distances are found point by point.
out vec4 vClip;
void main() {
    vClip = vec4(vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0, 0.0, 1.0);
    gl_Position = vClip;
}
