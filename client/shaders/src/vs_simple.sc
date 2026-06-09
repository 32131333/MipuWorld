$input a_position, a_normal, a_color0
$output v_color0, v_normal

#include <bgfx_shader.sh>

uniform vec4 u_color;
uniform float u_Brightness;

void main()
{
    v_normal = mul(u_model[0], vec4(a_normal, 0.0)).xyz;
    gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0));
    //v_color0 = a_color0;
    v_color0 = vec4(u_color.xyz, u_color[3]);
}
