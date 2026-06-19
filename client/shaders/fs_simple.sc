$input v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>

uniform vec4 u_ScreenSize;

// uniform vec4 u_Material;
uniform vec4 u_MeshParams;
SAMPLER2D(s_MeshTexture, 0);

void main()
{
    vec4 albedo = v_color0;
    vec3 normal = normalize(v_normal);

    if (u_MeshParams.x == 1.0) {
        albedo = texture2D(s_MeshTexture, v_texcoord0);
    }


    gl_FragData[0] = albedo;
    gl_FragData[1] = vec4(normal * 0.5 + 0.5, 1.0);
    gl_FragData[2] = v_material0;// u_Material;
}
