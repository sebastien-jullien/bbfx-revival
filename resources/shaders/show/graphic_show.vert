#version 330 core
// The same shapes on the whole view, or on a panel of the scene. No buffer: the corners are counted.
uniform vec4 shown;             // 0 the whole view, 1 a panel; height of the panel, its shape
uniform mat4 projection;
uniform mat4 worldViewProj;
out vec2 vAt;
flat out float vAspect;
void main() {
    vec2 corner = vec2(gl_VertexID == 1 || gl_VertexID == 2 || gl_VertexID == 4 ? 0.5 : -0.5, gl_VertexID == 2 || gl_VertexID == 4 || gl_VertexID == 5 ? 0.5 : -0.5);
    if (shown.x > 0.5) {
        vAspect = shown.z;
        vAt = corner * vec2(vAspect, 1.0);
        gl_Position = worldViewProj * vec4(vAt * shown.y, 0.0, 1.0);
    } else {
        vAspect = abs(projection[1][1] / projection[0][0]);
        gl_Position = vec4(corner * 2.0, 0.0, 1.0);
        vAt = corner * vec2(vAspect, sign(projection[1][1]));       // OGRE turns the picture over when it draws into a texture
    }
}
