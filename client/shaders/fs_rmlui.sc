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
            gl_FragColor = texture2D(s_gBufferAlbedo, v_texcoord0);
        } else {
            gl_FragColor = texture2DLod(s_gBufferAlbedo, v_texcoord0, 0.0);
        }
    }
}