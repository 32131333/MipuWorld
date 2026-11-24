$input v_color0, v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo, 0);

uniform vec4 u_MeshParams;

void main()
{
    gl_FragColor = v_color0;

    if (u_MeshParams.x > 0.0f) { // Текстура использовалаась в рендере
        /*vec4 texColor = texture2D(s_gBufferAlbedo, v_texcoord0);
        gl_FragColor = texColor * v_color0;*/
        gl_FragColor = texture2D(s_gBufferAlbedo, v_texcoord0);
    }
}