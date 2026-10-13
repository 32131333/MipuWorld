$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_f, 0);

void main() {
    const float uKnee = 1.0;
    const float uThreshold = 0.8;

    vec3 c = texture2D(s_f, v_texcoord0).rgb;
    
    //float b = dot(c, vec3(0.2126, 0.7152, 0.0722)); // Яркость по Rec.709. Она по восприятию глаза
    float b = max(c.r, max(c.g, c.b)); // Яркость. Просто максимум любого канала

    // мягкий порог: ниже threshold — 0, выше threshold+knee — 1
    float factor = smoothstep(uThreshold, uThreshold + uKnee, b);

    gl_FragColor = vec4(c * factor, 1.0);
}