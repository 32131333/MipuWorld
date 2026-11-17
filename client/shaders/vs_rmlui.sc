$input a_position, a_color0, a_texcoord0
$output v_color0, v_texcoord0

#include <bgfx_shader.sh>

uniform vec4 u_MeshGlobalTransform; // xy = translation

void main()
{
    vec2 pos = a_position.xy + u_MeshGlobalTransform.xy;
    gl_Position = mul(u_viewProj, vec4(pos, 0.0, 1.0));
    v_color0    = a_color0;
    v_texcoord0 = a_texcoord0;
}