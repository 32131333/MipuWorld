$input a_position, a_color0, a_normal
$output v_color0, v_normal, v_lightDir

#include <bgfx_shader.sh>

uniform vec4 u_color;
uniform vec3 u_lightdir;

void main()
{
    v_normal = mul(u_model[0], vec4(a_normal, 0.0)).xyz;
    gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0));
    //v_color0 = a_color0;
    v_color0 = u_color;
    v_lightDir = u_lightdir;
}
