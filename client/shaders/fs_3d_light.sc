#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo,   0);
SAMPLER2D(s_gBufferNormal,   1);
SAMPLER2D(s_gBufferMaterial, 2);
SAMPLER2D(s_gBufferDepth,    3);

uniform vec4 u_lightPos;
uniform vec4 u_lightColor;
uniform vec4 u_lightRadius;
uniform vec4 u_LightParams;

uniform vec4 u_ScreenSize;

vec3 getPositionFromDepth(vec2 uv, float depth)
{
    vec4 clipPos = vec4(uv.x * 2.0 - 1.0, (1.0 - uv.y) * 2.0 - 1.0, depth, 1.0);
    
    vec4 viewPos = mul(u_invProj, clipPos);
    viewPos /= viewPos.w; 
    
    vec4 worldPos = mul(u_invView, viewPos);
    return worldPos.xyz;
}

void main() {
    vec2 uv = gl_FragCoord.xy / u_ScreenSize.xy;
    float depth = texture2D(s_gBufferDepth, uv).x;
    
    if (depth >= 1.0) {
        discard;
    }

    vec4 albedo = texture2D(s_gBufferAlbedo, uv);
    vec3 rawNormal = texture2D(s_gBufferNormal, uv).xyz;

    // Материал
    vec4 material = texture2D(s_gBufferMaterial, uv);
    float Emissive = material.x;
    
    vec3 normal = normalize(rawNormal * 2.0 - 1.0);
    vec3 worldPos = getPositionFromDepth(uv, depth);

    vec3 lightPosition = u_lightPos.xyz;
    vec3 lightColor    = u_lightColor.rgb * u_lightColor.a;

    vec3 lightDir = vec3(0.0, 0.0, 0.0);
    float attenuation = 0.0;

    float lightType = u_LightParams.w;
    
    vec3 positionToLight = lightPosition - worldPos;
    float distance = length(positionToLight);
    
    lightDir = normalize(positionToLight);
    attenuation = max(0.0, 1.0 - (distance / u_lightRadius.x));

    if (lightType == 1.0) {
        //gl_FragData[0] = vec4(1.0, 0.0, 0.0, 1.0);
        //return;
        vec3 spotDirection = normalize(u_LightParams.xyz); 
        
        float currentCutoff = dot(-lightDir, spotDirection); 
        
        float innerCutoff = u_lightRadius.y;
        float outerCutoff = u_lightRadius.z;

        float spotIntensity = clamp((currentCutoff - outerCutoff) / (innerCutoff - outerCutoff), 0.0, 1.0);
        attenuation *= spotIntensity;
    }

    float diffuseFactor = max(dot(normal, lightDir), 0.0);


    float finalLightPower = diffuseFactor * attenuation;
    finalLightPower = max(
        finalLightPower
            - Emissive
        , 0.0
    );

    gl_FragData[0] = vec4(albedo.rgb * (finalLightPower * lightColor), 1.0);
}