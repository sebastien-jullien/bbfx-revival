#version 330 core
// The box around the shape: 36 corners counted, no buffer.
uniform mat4 worldViewProj;
out vec4 vClip;
void main() {
    const int kCorners[36] = int[36](0, 2, 1, 1, 2, 3, 4, 5, 6, 5, 7, 6, 0, 1, 4, 1, 5, 4, 2, 6, 3, 3, 6, 7, 0, 4, 2, 2, 4, 6, 1, 3, 5, 3, 7, 5);
    int c = kCorners[gl_VertexID % 36];
    vClip = worldViewProj * vec4(float(c & 1) - 0.5, float((c >> 1) & 1) - 0.5, float(c >> 2) - 0.5, 1.0);
    gl_Position = vClip;
}
