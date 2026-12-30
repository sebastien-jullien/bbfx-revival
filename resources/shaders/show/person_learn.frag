#version 330 core
// Learns an empty stage: the average of its pictures, and in alpha how much each point trembles.
uniform sampler2D imageTex;
uniform sampler2D stageTex;             // what is known so far
uniform float share;                    // part of this picture in the average: 1, 1/2, 1/3...
out vec4 fragColor;
void main() {
    vec2 at = gl_FragCoord.xy / vec2(textureSize(stageTex, 0));
    vec4 known = texelFetch(stageTex, ivec2(gl_FragCoord.xy), 0);
    vec3 now = texture(imageTex, at).rgb;
    fragColor = vec4(mix(known.rgb, now, share), share >= 1.0 ? 0.0 : mix(known.a, distance(now, known.rgb), share));
}
