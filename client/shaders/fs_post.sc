$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo,   0);
SAMPLER2D(s_gBufferNormal,   1);
SAMPLER2D(s_gBufferMaterial, 2);
SAMPLER2D(s_gBufferDepth,    3);
SAMPLER2D(s_gBufferLight,    4);

uniform vec4 u_FogData;
uniform vec4 u_FogColor;

uniform vec4 u_skyHorizonColor;
uniform vec4 u_skyColor;

vec3 getPositionFromDepth(vec2 uv, float depth)
{
    vec4 clipPos = vec4(uv.x * 2.0 - 1.0, (1.0 - uv.y) * 2.0 - 1.0, depth, 1.0);
    
    vec4 viewPos = mul(u_invProj, clipPos);
    viewPos /= viewPos.w; 
    
    vec4 worldPos = mul(u_invView, viewPos);
    return worldPos.xyz;
}

vec3 getSkyColor(vec2 v, vec3 cameraPos) {
    float horizontFactor = u_skyHorizonColor.w;
    if (horizontFactor == 0.0) return u_skyColor.rgb;

    vec3 worldPos = getPositionFromDepth(v, 1.0);
    vec3 pixelDir = normalize(worldPos - cameraPos);

    float verticalLook = max(pixelDir.y, 0.0001);

    float atmosphericDepth = 0.1 / verticalLook;

    float horizonBlend = exp(-atmosphericDepth * (1.0 / horizontFactor));
    
    horizonBlend = clamp(horizonBlend, 0.0, 1.0);

    vec3 finalSkyColor = mix(u_skyHorizonColor.xyz, u_skyColor.xyz, horizonBlend);

    return finalSkyColor;  
}

void main() {
    // v_texcoord0;
    // vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    vec4 albedo = texture2D(s_gBufferAlbedo, v_texcoord0);
    vec4 light = texture2D(s_gBufferLight, v_texcoord0);
    //gl_FragColor = light;
    //return;

    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    // Материал
    vec4 material = texture2D(s_gBufferMaterial, v_texcoord0);
    float Emissive = material.x;
    
    vec4 finalColor = vec4(0.0, 0.0, 0.0, 1.0);

    // Если нулевая глубина
    if (depth >= 1) {
        if (u_skyColor.w == 0.0) {
            finalColor = vec4(0.0, 0.0, 0.0, 0.0);
        } else {
            finalColor = vec4(getSkyColor(v_texcoord0, cameraPos), 1.0);
        }
        finalColor = mix(finalColor, light, light.a);
    } else {
        vec3 solidColor = albedo.rgb * light.rgb;
        
        if (Emissive > 0.0) {
            solidColor = mix(solidColor, albedo.rgb, Emissive);
        }

        float transparentAlpha = light.a; 
        finalColor.rgb = mix(solidColor, light.rgb, transparentAlpha);



        vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);

        // Первый эффект: туман
        float fogFactor = 0.0;
        if (u_FogData.x == 1.0) {
            float fogStart = u_FogData.y;
            float fogEnd = u_FogData.z;

            float fogDistance = length(worldPos - cameraPos);
            fogFactor = clamp((fogEnd - fogDistance) / (fogEnd - fogStart), 0.0, 1.0);

            vec3 fogColor = u_FogColor.xyz;
            if (u_FogColor.w == 0.0) {
                fogColor = getSkyColor(v_texcoord0, cameraPos);
            }

            finalColor = mix(vec4(fogColor, 1.0), finalColor, fogFactor);
        }
    }

    gl_FragColor = finalColor;
}