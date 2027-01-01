#version 330 core
// Shows the person, their plain silhouette or their outline.
uniform sampler2D imageTex;
uniform sampler2D shapeTex;
uniform vec2 size;
uniform vec4 look;                      // 0: person, 1: silhouette, 2: outline; softness; width of the line; 1: empty ground
uniform vec4 colour;
out vec4 fragColor;
void main() {
    vec2 at = gl_FragCoord.xy / size;
    float soft = 0.06 + 0.44 * look.y, part;
    int kind = int(look.x + 0.5);
    if (kind == 2) {
        // Where the shape changes within reach of the line.
        float low = 1.0, high = 0.0;
        for (int i = 0; i < 24; ++i) {
            float turn = 6.2831853 * float(i) / 24.0;
            float near = texture(shapeTex, at + vec2(cos(turn) * size.y / size.x, sin(turn)) * look.z * 0.5).r;
            low = min(low, near);
            high = max(high, near);
        }
        part = smoothstep(0.5 - soft, 0.5 + soft, high) * (1.0 - smoothstep(0.5 - soft, 0.5 + soft, low));
    } else part = smoothstep(0.5 - soft, 0.5 + soft, texture(shapeTex, at).r);
    vec3 shown = kind == 0 ? texture(imageTex, at).rgb : colour.rgb;
    // Empty ground: the full colour, and its share beside it. Whoever reads the picture multiplies.
    fragColor = look.w > 0.5 ? vec4(part > 0.0 ? shown : vec3(0.0), part) : vec4(shown * part, 1.0);
}
