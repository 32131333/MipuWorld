$input v_position, v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>

#include <bgfx_shader.sh>

uniform vec4 u_lightPos;
uniform vec4 u_skyColor;
uniform vec4 u_lightColor;
uniform vec4 u_Brightness;
uniform vec4 u_Ambient;
uniform vec4 u_MeshParams;
uniform vec4 u_morningMidnightCol;
uniform vec4 u_MeshEmissiveFactor;

SAMPLER2D(s_MeshTexture, 0);
SAMPLER2D(s_MeshMaterialMap, 1);
SAMPLER2D(s_MeshEmissiveMap, 3);

float getBrightness() {
    float b = u_Brightness.x;

    if (u_Brightness.y>0.0) {
        if (u_lightPos.y < 0.1) {
            b = mix(0.0, b, clamp(pow(1.0+u_lightPos.y, 3), 0.0, 1.0));
        }
    }
    return b;
}
float getA() {
    float a = u_Ambient.x;

    if (u_Brightness.y>0.0 && u_lightPos.y < 0.1) {
        a = mix(min(0.12, u_Ambient.x), a, clamp(pow(1.0+u_lightPos.y, 3), 0.0, 1.0));
    }
    return a;
}

vec3 getWorldLightColor() {
    vec3 lightColor    = u_lightColor.rgb * u_lightColor.a;

    if (u_lightColor.a == 0.0) {
        // Что-то в духе тинта
        lightColor = mix(u_skyColor.rgb, vec3(1.0, 1.0, 1.0), 0.35);
    }

    if (u_Brightness.y > 0.0) {  
        vec3 lightPosition = u_lightPos.xyz;
        float h = abs(lightPosition.y);

        float phase = 0.75; // Фаза утра / заката
        if (phase >= h) {
            float d = clamp(phase - h, 0.0, 1.0);
            lightColor = mix(lightColor, u_morningMidnightCol.rgb, pow(d, 4));
        }
    }

    return lightColor;
}

void main()
{
    vec4 albedo = v_color0;

    uint params = floatBitsToUint(u_MeshParams.x) & 0x007FFFFFu;
    bool hasTexture = (params & (1u << 0u)) != 0u;
    bool hasTextureMipmaps = (params & (1u << 4u)) != 0u;

    if (hasTexture) {
        if (hasTextureMipmaps) {
            albedo = texture2D(s_MeshTexture, v_texcoord0);
        } else {
            albedo = texture2DLod(s_MeshTexture, v_texcoord0, 0.0);
        }
    }

    vec3 sunlight = getWorldLightColor();

    vec3 normal = normalize(v_normal);
    float diffuse = max(dot(normal, u_lightPos.xyz), 0.0);
    vec3 diffuseLight = diffuse * sunlight;
    
    vec3 glassColor = albedo.rgb * (getA() + diffuseLight * getBrightness());
    
    gl_FragColor = vec4(glassColor, albedo.a);
}
