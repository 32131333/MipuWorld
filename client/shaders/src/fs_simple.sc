$input v_color0, v_normal

#include <bgfx_shader.sh>

uniform vec4 u_Material;

void main()
{
    gl_FragData[0] = v_color0;
    vec3 normal = normalize(v_normal);
    gl_FragData[1] = vec4(normal * 0.5 + 0.5, 1.0);
    gl_FragData[2] = u_Material;
}
