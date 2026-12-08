$input v_color0, v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo, 0);

SAMPLER2D(s_MipmapX2,  1);
SAMPLER2D(s_MipmapX4,  2);
SAMPLER2D(s_MipmapX8,  3);
SAMPLER2D(s_MipmapX16, 4);
uniform vec4 u_pixelSize;

uniform vec4 u_MeshParams;

void main()
{
    gl_FragColor = v_color0;

    if (u_MeshParams.x > 0.0) {
        if (u_MeshParams.w > 0.0) {
            // Получаем размер базовой текстуры в пикселях.
            // Если u_pixelSize.xy — это размер одного текселя (1.0 / width, 1.0 / height):
            vec2 texSize = 1.0 / u_pixelSize.xy; 
            // (Если в u_pixelSize.xy уже лежат ширина и высота, просто напишите: vec2 texSize = u_pixelSize.xy;)

            // Вычисляем скорость изменения текстурных координат в текселях на 1 пиксель экрана
            vec2 dx = dFdx(v_texcoord0) * texSize;
            vec2 dy = dFdy(v_texcoord0) * texSize;

            // Находим максимальное сжатие по осям X и Y
            float deltaMaxSqr = max(dot(dx, dx), dot(dy, dy));

            // 0.5 * log2(x^2) эквивалентно log2(x), но работает быстрее без извлечения корня sqrt()
            float mipFloat = clamp(0.5 * log2(max(deltaMaxSqr, 1.0)), 0.0, 4.0);
        
            int mipLevel = int(floor(mipFloat));
            float blend = smoothstep(0.7, 1.0, fract(mipFloat)); // Плавный переход при зуме

            if (mipLevel == 0) {
                vec4 tex0 = texture2D(s_gBufferAlbedo, v_texcoord0);
                vec4 tex1 = texture2D(s_MipmapX2, v_texcoord0);
                gl_FragColor = mix(tex0, tex1, blend);
            } 
            else if (mipLevel == 1) {
                vec4 tex1 = texture2D(s_MipmapX2, v_texcoord0);
                vec4 tex2 = texture2D(s_MipmapX4, v_texcoord0);
                gl_FragColor = mix(tex1, tex2, blend);
            } 
            else if (mipLevel == 2) {
                vec4 tex2 = texture2D(s_MipmapX4, v_texcoord0);
                vec4 tex3 = texture2D(s_MipmapX8, v_texcoord0);
                gl_FragColor = mix(tex2, tex3, blend);
            } 
            else if (mipLevel == 3) {
                vec4 tex3 = texture2D(s_MipmapX8, v_texcoord0);
                vec4 tex4 = texture2D(s_MipmapX16, v_texcoord0);
                gl_FragColor = mix(tex3, tex4, blend);
            } 
            else {
                gl_FragColor = texture2D(s_MipmapX16, v_texcoord0);
            }
        } else {
            gl_FragColor = texture2D(s_gBufferAlbedo, v_texcoord0);
        }
    }
}