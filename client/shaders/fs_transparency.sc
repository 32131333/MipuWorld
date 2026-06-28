$input v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>

uniform vec4 u_lightPos;
uniform vec4 u_skyColor;
uniform vec4 u_lightColor;
uniform vec4 u_Brightness;
uniform vec4 u_Ambient;
uniform vec4 u_MeshParams;

SAMPLER2D(s_MeshTexture, 0);

void main()
{
    //gl_FragData[0] = vec4(1.0, 1.0, 1.0, 1.0);
    //return;

    vec4 texColor = v_color0;
    if (u_MeshParams.x == 1.0) {
        texColor *= texture2D(s_MeshTexture, v_texcoord0);
    }
    
    vec3 sunlight = u_lightColor.rgb * u_lightColor.a;
    if (u_lightColor.a == 0) {
        // Что-то в духе тинта
        sunlight = mix(u_skyColor.rgb, vec3(1.0, 1.0, 1.0), 0.35);
    }

    vec3 normal = normalize(v_normal);
    float diffuse = max(dot(normal, u_lightPos.xyz), 0.0);
    vec3 diffuseLight = diffuse * sunlight;
    
    vec3 glassColor = texColor.rgb * (u_Ambient.x + diffuseLight * u_Brightness.x);
    
    gl_FragColor = vec4(glassColor, texColor.a);
}
