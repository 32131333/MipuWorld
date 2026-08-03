$input a_position, a_normal, a_texcoord0, i_data0, i_data1, i_data2, i_data3, i_data4
$output v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>

SAMPLER2D(s_MeshNormalMap, 2);

uniform vec4 u_color;
uniform vec4 u_Material; 
uniform vec4 u_ScreenSize;
uniform vec4 u_MeshParams;

void main()
{
    mat4 modelMatrix = mtxFromCols(
        vec4(i_data0.xyz, 0.0), //  0,  1,  2,  3
        vec4(i_data1.xyz, 0.0), //  4,  5,  6,  7
        vec4(i_data2.xyz, 0.0), //  8,  9, 10, 11
        vec4(i_data3.xyz, 1.0)  // 12, 13, 14, 15
    );

    float emissive;
    float roughness;
    float specular;
    float metalness;
    vec4 finalColor;

    /*uint packedBits = asuint(i_data3.w);
    uint packedBits1 = asuint(i_data2.w);*/
    
    if (false /*u_ScreenSize.z == 0.0*/) {
        // Если без инстансинга(я записал параметр в u_ScreenSize.z)
        emissive   = u_Material.x;
        roughness  = u_Material.y;
        specular  = u_Material.z;
        metalness = u_Material.w;
        finalColor = u_color;
    } else {
        /*
        // packFloats(Emissive, Roughness, Specular, 1.0f)
        emissive  = float((packedBits >> 0u)  & 0xffu) / 255.0; // uR
        roughness = float((packedBits >> 8u)  & 0xffu) / 255.0; // uG
        specular  = float((packedBits >> 16u) & 0xffu) / 255.0; // uB
        // (packedBits >> 24u) — это Альфа (1.0f)

        // packFloats(Metalness, 0.0f, 0.0f, 1.0f)
        metalness = float((packedBits1 >> 0u) & 0xffu) / 255.0; // uR
        */

        // Другое решение
        emissive = i_data0.w;
        roughness = i_data1.w;
        specular = i_data2.w;
        metalness = i_data3.w;
        // На это задействуется меньше мощностей, так как не требует сувания битов и превращение в float
        // Но во всяком это решение провалится, если появятся другие ползунки 

        finalColor = i_data4;
    }

    gl_Position = mul(u_viewProj, mul(modelMatrix, vec4(a_position, 1.0)));
    
    if (u_MeshParams.z == 0.0) {
        v_normal = mul(modelMatrix, vec4(a_normal, 0.0)).xyz;
    } else {
        v_normal = mul(modelMatrix, vec4(texture2DLod(s_MeshNormalMap, a_texcoord0, 0.0).xyz * 2.0 - 1.0, 0.0)).xyz;
    }

    v_texcoord0 = a_texcoord0;

    //metalness = 0.0;
    v_color0 = finalColor;
    v_material0 = vec4(emissive, roughness, specular, metalness);
}
