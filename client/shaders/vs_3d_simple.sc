$input a_position

#include <bgfx_shader.sh>

void main()
{
    // Используется только для примитивов!!!!
    // На данный момент используется для освещения
    gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0));
}