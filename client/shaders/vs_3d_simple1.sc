$input a_position, a_normal, a_texcoord0, i_data0, i_data1, i_data2, i_data3, i_data4

#include <bgfx_shader.sh>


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

    gl_Position = mul(u_viewProj, mul(modelMatrix, vec4(a_position, 1.0)));
}