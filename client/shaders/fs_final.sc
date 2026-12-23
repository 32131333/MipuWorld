$input v_texcoord0

#include <bgfx_shader.sh>

uniform vec4 u_ScreenSize;

SAMPLER2D(s_gBufferAlbedo, 0); // А ета конечный кадр
SAMPLER2D(s_gBufferAO, 1); // БЛЮМ!!
/* 

ВАЖНО!
Я переиспользовал сэмплеры.
Мне лень создавать много юнифором
Хотя юниформные сэмплеры - это OpenGL

*/

vec3 ACESFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    //gl_FragColor = texture2DLod(s_b, v_texcoord0, 0.0);
    //return;
    if (u_ScreenSize.w == 0.0) {
        gl_FragColor = texture2DLod(s_gBufferAlbedo, v_texcoord0, 0.0);
        return;
    }

    vec3 scene = texture2DLod(s_gBufferAlbedo, v_texcoord0, 0.0).rgb;
    vec3 bloom = texture2DLod(s_gBufferAO, v_texcoord0, 0.0).rgb;
    const float uBloomIntensity = 0.7;

    vec3 color = scene + bloom * uBloomIntensity;

    // Несмотря на то, что у меня теперь вся сцена поддерживает HDR
    // 1. Вся рисовка сцены строилась на диапазоне [0.0, 1.0]
    // 2. С ACESFilm небо становится каким-то пасмурным
    // 3. Второе изменение цвета(переход от линейного к sRGB) вообще всё пересвечивает. Может, это происходит нативно?

    //color = ACESFilm(color);
    //color = pow(color, vec3(1.0 / 2.2, 1.0 / 2.2, 1.0 / 2.2));

    gl_FragColor = vec4(color, 1.0);
}