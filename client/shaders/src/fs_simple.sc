$input v_color0, v_normal

#include <bgfx_shader.sh>

void main()
{
    gl_FragData[0] = v_color0;
    vec3 normal = normalize(v_normal);
    gl_FragData[1] = vec4(normal * 0.5 + 0.5, 1.0);
    //gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
}
