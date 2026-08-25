$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo,    0);
SAMPLER2D(s_gBufferNormal,    1);
SAMPLER2D(s_gBufferMaterial,  2);
SAMPLER2D(s_gBufferDepth,     3);
SAMPLER2D(s_gBufferLight,     4);
SAMPLER2D(s_gBufferShadowMap, 5);

uniform vec4 u_FogData;
uniform vec4 u_FogColor;

uniform vec4 u_skyHorizonColor;
uniform vec4 u_skyColor;

uniform vec4 u_lightPos;
uniform vec4 u_lightColor;

uniform vec4 u_ScreenSize;

uniform vec4 u_Ambient;
uniform vec4 u_Brightness;

uniform vec4 u_morningMidnightCol;

uniform mat4 u_shadowMatrix;

vec3 getPositionFromDepth(vec2 uv, float depth)
{
    vec4 clipPos = vec4(uv.x * 2.0 - 1.0, (1.0 - uv.y) * 2.0 - 1.0, depth, 1.0);
    
    vec4 viewPos = mul(u_invProj, clipPos);
    viewPos /= viewPos.w; 
    
    vec4 worldPos = mul(u_invView, viewPos);
    return worldPos.xyz;
}


float getBrightness() {
    float b = u_Brightness.x;

    if (u_Brightness.y) {
        if (u_lightPos.y < 0.1) {
            float nightFactor = clamp(pow(1.0+u_lightPos.y, 3), 0.0, 1.0);
            b = mix(0.0, b, nightFactor);
        }
    }
    return b;
}
float getA() {
    float a = u_Ambient.x;

    if (u_Brightness.y > 0.0 && u_lightPos.y < 0.1) {
        float nightFactor = clamp(pow(1.0+u_lightPos.y, 3), 0.0, 1.0);
        a = mix(min(0.12, u_Ambient.x), a, nightFactor);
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

vec3 getSkyColor(vec2 v, vec3 cameraPos) {
    // u_lightPos высчитывается на базе данных цикла и тригонометрических функций
    // значение уже и так полностью нормализовано
    // Поэтому нормализовать необязательно

    float horizontFactor = u_skyHorizonColor.w;
    if (horizontFactor == 0.0) return u_skyColor.rgb;

    vec3 worldPos = getPositionFromDepth(v, 1.0);
    vec3 pixelDir = normalize(worldPos - cameraPos);

    float verticalLook = max(pixelDir.y, 0.0001);

    float atmosphericDepth = 0.1 / verticalLook;

    float horizonBlend = exp(-atmosphericDepth * (1.0 / horizontFactor));

    horizonBlend = clamp(horizonBlend, 0.0, 1.0);

    float sunBlend = 0.0;


    // Солнце и закат
    vec3 lightPosition = u_lightPos.xyz;
    vec3 hor = u_skyHorizonColor.xyz; 
    vec3 sky = u_skyColor.xyz;

    //if (u_Brightness.z) sunBlend = mix(0.0, max(pow(pixelDir.y*u_lightPos.y+pixelDir.x*u_lightPos.x, 100), 0.0), clamp(pow(1.0+u_lightPos.y, 3), 0.0, 1.0));

    if (u_Brightness.z > 0.0) {
        // 3D dot product учтёт оси X, Y и Z
        // Направление к солнечному свету по камере, как-то так
        float dotNL = max(dot(pixelDir, u_lightPos.xyz), 0.0);
    
        // Рассчитываем яркое пятно солнца
        float sunDisc = 0.0;//pow(dotNL, 100.0);
        if (dotNL >= 0.5) {
            sunDisc = pow(dotNL, 10.0) * 0.5;
        }
        sunDisc += pow(dotNL, 100.0);

        // Кароч я пишу для себя
        // Чтобы солнце не занимало весь экран, я возвёл в 100-ую степень фактор(но здесь назван как диск)
        // изза проблем с цветом, при котором разный цвет создаёт разный размер солнца, я не могу как-нибудь дать уникальный цвет
        // но и возведение в 100-ую степень делает диск каким-то размытым
    
        // Плавное затухание солнца при погружении за горизонт
        float horizonFade = clamp(pow(1.0 + u_lightPos.y, 3.0), 0.0, 1.0);
    
        sunBlend = mix(0.0, sunDisc, horizonFade);
    }

    if (u_Brightness.y > 0.0) {
        // Фаза заката, где горизонт окрашивается в заданный цвет
        float h = abs(lightPosition.y);

        if (u_lightPos.y < 0.2) {
            float nightFactor = clamp(pow(1.0+u_lightPos.y, 3), 0.0, 1.0);
            
            sky = mix(sky*0.1, sky, nightFactor);
            hor = mix(hor*0.1, hor, nightFactor);
        }

        float phase = 0.8; // Фаза утра / заката
        if (phase > h) {
            float d = clamp(phase - h, 0.0, 1.0);

            if (u_Brightness.z > 0.0) {
                // Сжимаем диапазон [-1, 1] в [0, 1]
                float dotNL = dot(pixelDir.xz, u_lightPos.xz) * 0.5 + 0.5;
                d *= dotNL;
            }

            hor = mix(hor, u_morningMidnightCol.rgb, d);
        }
    }
    
    
    vec3 finalSkyColor = mix(hor, sky, horizonBlend);
    finalSkyColor = mix(finalSkyColor, vec3(1.0, 1.0, 1.0), sunBlend);

    return finalSkyColor;  
}


// Солнечный свет / AO
const vec3 samples[16] = {
    vec3( 0.5381,  0.1856,  0.4319),
    vec3( 0.1379,  0.5462,  0.3187),
    vec3(-0.2451, -0.3746,  0.6220),
    vec3( 0.3746, -0.2451,  0.7218),
    vec3(-0.5462, -0.1379,  0.5590),
    vec3(-0.1856,  0.5381,  0.4763),
    vec3( 0.4319, -0.5381,  0.4745),
    vec3(-0.4319,  0.2451,  0.6400),
    vec3( 0.0821,  0.3241,  0.1244),
    vec3(-0.1284, -0.1542,  0.2851),
    vec3( 0.2541,  0.0912,  0.8114),
    vec3(-0.3120,  0.2114,  0.4512),
    vec3( 0.1942, -0.4121,  0.2154),
    vec3(-0.0812,  0.4812,  0.7121),
    vec3( 0.3115, -0.1121,  0.5112),
    vec3(-0.2115, -0.2812,  0.3112)
};

// Я откуда-то украл AO
// но всяко
// Нужна: шумовая карта(для randomVec, UV * noiseScale) и юниформ из 192 дробных samples(ого)
// Мне пришлось долго пытаться сделать функцию рабочей, но врде наконец-то
float getRandomAngle(vec2 uv) {
    return fract(sin(dot(uv, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831853;
}
// Interleaved Gradient Noise (IGN)
float getIGN(vec2 screenPos) {
    vec3 magic = vec3(0.06711056, 0.00583715, 52.9829189);
    return fract(magic.z * fract(dot(screenPos, magic.xy))) * 6.2831853;
}

float _occlusion(vec3 fragPos, vec3 viewNormal, vec2 uv) {
    if (dot(viewNormal, -fragPos) < 0.0) {
        viewNormal = -viewNormal;
    }

    int kernelSize = 16;

    float radius    = 4.0;   // Ширина ореола тени (0.4 - 0.8)
    float bias      = 0.0002; // Микро-порог (чем МЕНЬШЕ, тем ближе тень к щели)
    float intensity = 1.5;   // Множитель силы (2.0 - 3.5)
    float power     = 1.5;   // Контрастность: 1.0 = линейно, 2.0+ = сочные тёмные стыки

    vec2 screenPos = uv * u_ScreenSize.xy;
    float angle = getIGN(screenPos);
    vec3 randDir = vec3(cos(angle), sin(angle), 0.0);



    vec3 tangent = normalize(randDir - viewNormal * dot(randDir, viewNormal));
    vec3 bitangent = cross(viewNormal, tangent);

    float occlusion = 0.0;

    for(int i = 0; i < kernelSize; i += 1)
    {
        vec3 s = samples[i];
        vec3 sampleOffset = tangent * s.x + bitangent * s.y + viewNormal * s.z;
        vec3 samplePos = fragPos + sampleOffset * radius;

        vec4 offset = vec4(samplePos, 1.0);
        offset = mul(u_proj, offset);
        
        float w = abs(offset.w) < 0.0001 ? 0.0001 : offset.w;
        offset.xyz /= w;
        
        vec2 sampleUV;
        sampleUV.x = offset.x * 0.5 + 0.5;
        sampleUV.y = -offset.y * 0.5 + 0.5;

        float rawDepth = texture2D(s_gBufferDepth, sampleUV).x;

        if (rawDepth >= 0.9999) {
            continue;
        }

        vec4 clipPos = vec4(sampleUV.x * 2.0 - 1.0, (1.0 - sampleUV.y) * 2.0 - 1.0, rawDepth, 1.0);
        vec4 sceneViewPos = mul(u_invProj, clipPos);
        sceneViewPos /= sceneViewPos.w;

        float distScene = length(sceneViewPos.xyz);
        float distSample = length(samplePos);

        float isOccluded = (distScene < distSample - bias) ? 1.0 : 0.0;

        float distBetween = length(sceneViewPos.xyz - fragPos);
        float rangeCheck = smoothstep(radius, 0.0, distBetween);

        occlusion += isOccluded * rangeCheck;
    }
    
    float occNormalized = (occlusion / float(kernelSize)) * intensity;
    float factor = clamp(1.0 - occNormalized, 0.0, 1.0);
    
    return pow(factor, power);
}





vec3 getSunLight(
    vec3 worldPos,
    vec3 cameraPos,
    vec3 normal,
    vec2 uv,
    float roughness, float specularStrength, float Metalness,
    vec3 viewPos, vec3 viewNormal
) {
    // Достаём различные переменные
    vec3 lightPosition = u_lightPos.xyz;
    vec3 lightColor    = getWorldLightColor();

    vec3 lightDir = lightPosition;
    float attenuation = u_lightPos.w * getBrightness();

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
        ao = _occlusion(
            viewPos,
            viewNormal,
            uv
        );
    }

    // Карта теней
    float shadow = 1.0;
    if (u_Brightness.a == 1.0) {

        vec4 shadowCoord = mul(u_shadowMatrix, vec4(worldPos, 1.0));
    
        if (shadowCoord.w > 0.0) {
            shadowCoord.xyz /= shadowCoord.w;
        }

        if (shadowCoord.x >= 0.0 && shadowCoord.x <= 1.0 &&
            shadowCoord.y >= 0.0 && shadowCoord.y <= 1.0 &&
            shadowCoord.z >= 0.0 && shadowCoord.z <= 1.0) {

            float closestDepth = texture2D(s_gBufferShadowMap, shadowCoord.xy).x;
            float currentDepth = shadowCoord.z;

            float bias = max(0.001 * (1.0 - dot(normal, lightDir)), 0.0002);

            if (currentDepth - bias > closestDepth) {
                shadow = 0.0; // В тени
            }
        }
    }


    
    finalLightPower = max(clamp(finalLightPower*ao*shadow, getA()*ao, 1.0), 0.0);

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

    return diffuseComponent + specularComponent*Metalness; 
}



// Финальный рендер
void main() {
    // v_texcoord0;
    
    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    vec4 albedo = texture2D(s_gBufferAlbedo, v_texcoord0);
    vec4 light = texture2D(s_gBufferLight, v_texcoord0);
    vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);
    vec3 normal = normalize(texture2D(s_gBufferNormal, v_texcoord0).xyz * 2.0 - 1.0);

    vec4 clipPos = vec4(v_texcoord0.x * 2.0 - 1.0, (1.0 - v_texcoord0.y) * 2.0 - 1.0, depth, 1.0);
    vec4 viewPosBuf = mul(u_invProj, clipPos);
    vec3 viewPos = viewPosBuf.xyz / viewPosBuf.w; 

    vec3 viewNormal = normalize(mul((mat3)u_view, normal));
    
    // Тест: проверка матрицы
    //vec3 matrixTest = abs(u_proj[3].xyz);
    //gl_FragColor = light*vec4(matrixTest, 1.0);
    //return;
    
    // Тест: только альбедо
    //gl_FragColor = albedo;
    //return;

    // Тест: позиция
    //gl_FragColor = vec4(abs(worldPos), 1.0);
    //return;
    
    // Тест: нормали
    //gl_FragColor = vec4(normal, 1.0);
    //return;

    // Тест: нормали вида
    //gl_FragColor = vec4(viewNormal, 1.0);
    //return;

    // Тест: только свет
    //gl_FragColor = light;
    //return;

    // Материал
    vec4 material = texture2D(s_gBufferMaterial, v_texcoord0);
    float Emissive = material.r;
    float Roughness = material.g;
    float Specular = material.b;
    float Metalness = material.a;
    
    vec4 finalColor = vec4(0.0, 0.0, 0.0, 1.0);

    // Если нулевая глубина
    if (depth >= 1.0) {
        if (u_skyColor.w == 0.0) {
            finalColor = vec4(0.0, 0.0, 0.0, 0.0);
        } else {
            finalColor = vec4(getSkyColor(v_texcoord0, cameraPos), 1.0);
        }
        finalColor = mix(finalColor, light, light.a);
    } else {
        vec3 sunlight = getSunLight(
            worldPos, cameraPos, normal, v_texcoord0,
            Roughness, Specular, Metalness,
            viewPos, viewNormal
        );

        //vec3 solidColor = vec3(0.0, 0.0, Metalness);
        vec3 solidColor = albedo.rgb * (1.0 - Metalness);

        solidColor = solidColor * (sunlight + light.rgb);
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