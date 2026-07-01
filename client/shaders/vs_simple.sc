$input a_position, a_normal, a_texcoord0, i_data0, i_data1, i_data2, i_data3, i_data4
$output v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>

uniform vec4 u_color;
uniform vec4 u_Material; 

void main()
{
    mat4 modelMatrix = mtxFromCols(
        vec4(i_data0.xyz, 0.0),
        vec4(i_data1.xyz, 0.0),
        vec4(i_data2.xyz, 0.0),
        vec4(i_data3.xyz, 1.0)
    );

    float emissive;
    float roughness;
    float specular;
    float metalness;
    vec4 finalColor;

    uint packedBits = (uint)(((i_data3.w - 0.5) / 0.5) * 4294967295.0f);
    
    if (packedBits == 0u) {
        emissive   = u_Material.x;
        roughness  = u_Material.y;
        specular  = u_Material.z;
        metalness = u_Material.w;
        finalColor = u_color;
    } else {
        emissive   = float((packedBits >> 0u)  & 0xff) / 255.0;
        roughness  = float((packedBits >> 8u)  & 0xff) / 255.0;
        specular   = float((packedBits >> 16u) & 0xff) / 255.0;
        metalness  = float((packedBits >> 24u) & 0xff) / 255.0;
        finalColor = i_data4;
    }

    gl_Position = mul(u_viewProj, mul(modelMatrix, vec4(a_position, 1.0)));
    v_normal = mul(modelMatrix, vec4(a_normal, 0.0)).xyz;
    v_texcoord0 = a_texcoord0;

    v_color0 = finalColor;
    v_material0 = vec4(emissive, roughness, specular, metalness);
}
