$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo, 0);

uniform vec4 u_AOBLDir; // переиспользован

#if BGFX_SHADER_LANGUAGE_GLSL
float w[5] = float[](
    0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216
);
#else
const float w[5] = {
    0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216
};
#endif

void main() {
    vec3 sum = texture2D(s_gBufferAlbedo, v_texcoord0).rgb * w[0];

    for (int i = 1; i < 5; ++i) {
        vec2 off = u_AOBLDir.xy * u_viewTexel.xy * float(i);
        sum += texture2D(s_gBufferAlbedo, v_texcoord0 + off).rgb * w[i];
        sum += texture2D(s_gBufferAlbedo, v_texcoord0 - off).rgb * w[i];
    }

    gl_FragColor = vec4(sum, 1.0);
}