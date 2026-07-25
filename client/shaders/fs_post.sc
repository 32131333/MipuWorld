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

uniform vec4 u_lightPos;
uniform vec4 u_lightColor;

uniform vec4 u_ScreenSize;

uniform vec4 u_Ambient;
uniform vec4 u_Brightness;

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


// Солнечный свет / AO


// Функция хеша для получения псевдослучайного числа по координатам
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float calculateAO(vec2 uv, vec3 worldPos, vec3 worldNormal)
{
    vec3 viewPos   = mul(u_view, vec4(worldPos, 1.0)).xyz;
    vec3 viewNorm  = normalize(mul(u_view, vec4(worldNormal, 0.0)).xyz);

    vec2 noiseScale = vec2(800.0, 600.0);
    vec3 randVec    = normalize(vec3(
        hash(uv * noiseScale) * 2.0 - 1.0,
        hash(uv * noiseScale + 0.5) * 2.0 - 1.0,
        hash(uv * noiseScale + 1.0) * 2.0 - 1.0
    ));
    vec3 tangent   = normalize(randVec - viewNorm * dot(randVec, viewNorm));
    vec3 bitangent = cross(viewNorm, tangent);

    float radius = 0.75;
    float bias   = 0.001;
    float occlusion = 0.0;
    const int numSamples = 8;

    // HLSL-совместимый массив
    vec3 kernel[8];
    kernel[0] = vec3( 0.5381,  0.1856,  0.4319);
    kernel[1] = vec3( 0.1379,  0.5462,  0.3187);
    kernel[2] = vec3(-0.2451, -0.3746,  0.6220);
    kernel[3] = vec3( 0.3746, -0.2451,  0.7218);
    kernel[4] = vec3(-0.5462, -0.1379,  0.5590);
    kernel[5] = vec3(-0.1856,  0.5381,  0.4763);
    kernel[6] = vec3( 0.4319, -0.5381,  0.4745);
    kernel[7] = vec3(-0.4319,  0.2451,  0.6400);

    for (int i = 0; i < numSamples; ++i)
    {
        vec3 sampleDir = 
            tangent   * kernel[i].x + 
            bitangent * kernel[i].y + 
            viewNorm  * kernel[i].z;

        vec3 sampleViewPos = viewPos + sampleDir * radius;

        vec4 clipPos = mul(u_proj, vec4(sampleViewPos, 1.0));
        clipPos.xyz /= clipPos.w;
        vec2 sampleUV = clipPos.xy * 0.5 + 0.5;
        sampleUV.y = 1.0 - sampleUV.y;

        if (sampleUV.x >= 0.0 && sampleUV.x <= 1.0 && 
            sampleUV.y >= 0.0 && sampleUV.y <= 1.0)
        {
            float sampleDepth = texture2D(s_gBufferDepth, sampleUV).r;

            vec4 clipSample = vec4(
                sampleUV.x * 2.0 - 1.0,
                (1.0 - sampleUV.y) * 2.0 - 1.0,
                sampleDepth,
                1.0
            );
            vec4 viewSample = mul(u_invProj, clipSample);
            viewSample.xyz /= viewSample.w;

            float rangeCheck = smoothstep(0.0, 1.0, 
                radius / length(viewSample.xyz - viewPos));
            
            if (sampleViewPos.z > viewSample.z + bias)
            {
                occlusion += rangeCheck;
            }
        }
    }

    occlusion /= float(numSamples);
    return occlusion;
}

vec3 getSunLight(
    vec3 worldPos,
    vec3 cameraPos,
    vec3 normal,
    vec2 uv,
    float roughness, float specularStrength, float Metalness
) {
    // Достаём различные переменные
    vec3 lightPosition = u_lightPos.xyz;
    vec3 lightColor    = u_lightColor.rgb * u_lightColor.a;

    if (u_lightColor.a == 0.0) {
        // Что-то в духе тинта
        lightColor = mix(u_skyColor.rgb, vec3(1.0, 1.0, 1.0), 0.35);
    }

    vec3 lightDir = lightPosition;
    float attenuation = u_lightPos.w * u_Brightness.x;

    // Солнечный / направленный
    // Срабатывает только 1 раз. Даже если дневной свет и выключен, он служит для большинство частей
    // У солнце нету затухания
    // u_LightParams.x отвечает за то, работает ли солнце
    // В первый раз шейдер гарантированно срабатывает, чтобы хотябы что-то
    // u_lightPos здесь работает как направление к солнцу

    float diffuseFactor = max(dot(normal, lightDir), 0.0);

    float finalLightPower = diffuseFactor * attenuation;
    
    float AOEnabled = u_Ambient.y;

    float ao = 1.0;
    float ao1 = 1.0;
    if (AOEnabled == 1.0) {
        ao = calculateAO(
            uv,
            worldPos,
            normal
        );

        // Более слабая версия
        ao1 = mix(ao, 1.0, 0.75); 
    }

    finalLightPower = max(clamp(finalLightPower * ao1, u_Ambient.x*ao1, 1.0), 0.0);

    vec3 diffuseComponent = finalLightPower * lightColor;

    // Тестовый блок: Specular
    vec3 specularComponent = vec3(0.0, 0.0, 0.0);

    if (diffuseFactor > 0.0 && specularStrength > 0.0) {
        vec3 viewDir = normalize(cameraPos - worldPos);
        vec3 halfDir = normalize(lightDir + viewDir);
        float ndoth = max(dot(normal, halfDir), 0.0);

        // Превращаем Roughness в экспоненту блеска (Shininess). 
        // При roughness = 0.0 (гладкий) степень будет огромной (острый блик).
        // При roughness = 1.0 (матовый) степень будет маленькой (размытый блик).
        float shininess = exp2(10.0 * (1.0 - roughness) + 1.0); 

        // Считаем силу блика по Блинну-Фонгу
        float specFactor = pow(ndoth, shininess) * specularStrength;

        // Блик затухает так же, как солнце, и гасится окклюзией (ao), чтобы не блестеть в глубоких щелях
        specularComponent = lightColor * specFactor * attenuation * ao;
    }

    return diffuseComponent + specularComponent;//lerp(0.4, specularComponent, Metalness); 
}



// Финальный рендер
void main() {
    // v_texcoord0;
    // vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    vec4 albedo = texture2D(s_gBufferAlbedo, v_texcoord0);
    vec4 light = texture2D(s_gBufferLight, v_texcoord0);
    
    // Тест: только альбедо
    //gl_FragColor = albedo;
    //return;
    

    // Тест: только свет
    //gl_FragColor = light;
    //return;

    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    // Материал
    vec4 material = texture2D(s_gBufferMaterial, v_texcoord0);
    float Emissive = material.x;
    float Roughness = material.y;
    float Specular = material.z;
    float Metalness = 0.0;//material.w;
    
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
        vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);
        vec3 normal = normalize(texture2D(s_gBufferNormal, v_texcoord0).xyz * 2.0 - 1.0);

        vec3 sunlight = getSunLight(
            worldPos, cameraPos, normal, v_texcoord0,
            Roughness, Specular, Metalness
        );
        

        vec3 solidColor = albedo.rgb * (sunlight + light.rgb);
        if (Emissive > 0.0) {
            solidColor = mix(solidColor, albedo.rgb, Emissive);
        }

        float transparentAlpha = light.a; 
        finalColor.rgb = mix(solidColor, light.rgb, transparentAlpha);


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