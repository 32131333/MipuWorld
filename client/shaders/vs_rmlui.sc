$input a_position, a_color0, a_texcoord0
$output v_color0, v_texcoord0

#include <bgfx_shader.sh>

uniform mat4 u_MeshGlobalTransform;
uniform vec4 u_MeshParams;// yz = translation

void main()
{
    vec2 pos = a_position.xy + vec2(u_MeshParams.y, u_MeshParams.z);
    gl_Position = mul(u_viewProj, mul(u_MeshGlobalTransform, vec4(pos, 0.0, 1.0)));
    v_color0    = a_color0;
    v_texcoord0 = a_texcoord0;
}