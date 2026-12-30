#version 330 core
// Adds the ink of the jets, brings back a picture, wears the ink out.
#include <show_common.glsl>
#include <fluid.glsl>
uniform sampler2D inkTex;
uniform sampler2D beforeTex;            // all the ink, before it was carried
uniform sampler2D afterTex;             // and after: what the reading lost is given back
uniform sampler2D pictureTex;
uniform sampler2D wordsTex;
uniform vec4 life;                      // part kept, part of the picture brought back, 1: give back what was lost, ink of a jet in this step
uniform vec4 jetInks[8];                // color, level
uniform vec4 jets[8];
uniform vec4 more;                      // width of a jet, number of the step
uniform vec4 picture;                   // stretch across, down; 0 none, 1 as it is, 2 its light parts, 3 its dark parts; 1: words
uniform vec4 pictureInk;                // color of the light or dark parts
in vec2 uv;
out vec4 fragColor;

void main() {
    vec4 ink = textureLod(inkTex, uv, 0.0);
    if (life.z > 0.5) {
        vec4 was = texelFetch(beforeTex, ivec2(0), 0), is = texelFetch(afterTex, ivec2(0), 0);
        ink *= mix(vec4(1.0), clamp(was / max(is, vec4(1e-3)), 0.9, 1.1), step(1.0, is));
    }
    ink *= life.x;
    vec2 at = uv * vec2(grid.z, 1.0);
    for (int i = 0; i < 8; ++i) {
        if (jetInks[i].a <= 0.0) continue;
        vec2 d = at - jets[i].xy;
        if (grid.w > 1.5) d -= vec2(grid.z, 1.0) * round(d / vec2(grid.z, 1.0));
        float more_ = life.w * jetInks[i].a * exp(-dot(d, d) / (more.x * more.x) * 1.6);
        // The more there is, the less comes in: a jet left open never turns into a solid block.
        more_ *= 1.0 / (1.0 + ink.a * ink.a * 0.35);
        ink += vec4(jetInks[i].rgb, 1.0) * more_;
    }
    if (life.y > 0.0 && (picture.z > 0.5 || picture.w > 0.5)) {
        vec4 to = vec4(0.0);
        if (picture.z > 0.5) {
            vec2 p = (uv - 0.5) * picture.xy + 0.5;
            vec4 c = outside(p) ? vec4(0.0) : textureLod(pictureTex, p, 0.0);
            float light = dot(c.rgb, vec3(0.2126, 0.7152, 0.0722));
            to = picture.z < 1.5 ? vec4(c.rgb, 1.0) * c.a : vec4(pictureInk.rgb, 1.0) * c.a * smoothstep(0.15, 0.75, picture.z < 2.5 ? light : 1.0 - light) * pictureInk.a;
        }
        if (picture.w > 0.5) to = mix(to, vec4(pictureInk.rgb, 1.0) * pictureInk.a, textureLod(wordsTex, uv, 0.0).r);
        ink = mix(ink, to, life.y);
    }
    fragColor = held(max(sane(ink * (1.0 - smoothstep(0.35, 0.65, solidAt(uv))), 8.0), 0.0), hash13(vec3(gl_FragCoord.xy, more.y)));
}
