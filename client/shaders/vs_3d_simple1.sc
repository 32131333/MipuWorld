$input a_position, a_normal, a_texcoord0, i_data0, i_data1, i_data2, i_data3, i_data4

#include <bgfx_shader.sh>


uniform vec4 u_ScreenSize;
uniform vec4 u_MeshParams;
uniform mat4 u_MeshGlobalTransform;

void main()
{
    // Более простая версия vs_simple.sc
    // Если требуется передача только вершин и позиций
    // Без нормалей, без материалов и без цвета

    mat4 modelMatrix = mtxFromCols(
        vec4(i_data0.xyz, 0.0), //  0,  1,  2,  3
        vec4(i_data1.xyz, 0.0), //  4,  5,  6,  7
        vec4(i_data2.xyz, 0.0), //  8,  9, 10, 11
        vec4(i_data3.xyz, 1.0)  // 12, 13, 14, 15
    );

    gl_Position = mul(u_viewProj, mul(mul(u_MeshGlobalTransform, modelMatrix), vec4(a_position, 1.0)));
}