$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo,    0);
SAMPLER2D(s_gBufferNormal,    1);
SAMPLER2D(s_gBufferMaterial,  2);
SAMPLER2D(s_gBufferDepth,     3);
SAMPLER2D(s_gBufferLight,     4);
SAMPLER2D(s_gBufferShadowMap,     5);
SAMPLER2D(s_gBufferAO,        6);

uniform vec4 u_FogData;
uniform vec4 u_FogColor;

uniform vec4 u_BlueNoiseSize;

uniform vec4 u_skyHorizonColor;
uniform vec4 u_skyColor;

uniform vec4 u_lightPos;
uniform vec4 u_lightColor;

uniform vec4 u_ScreenSize;

uniform vec4 u_Ambient;
uniform vec4 u_Brightness;

uniform vec4 u_morningMidnightCol;

uniform mat4 u_shadowMatrix[3];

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

    if (u_Brightness.y > 0.0) {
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
    if (AOEnabled > 0.0) {
        ao = texture2DLod(s_gBufferAO, uv, 0.0).r;
    }

    /*// Карта теней
    float shadow = 1.0;
    if (u_Brightness.a > 0.0) {

        vec4 shadowCoord = mul(u_shadowMatrix, vec4(worldPos, 1.0));
    
        if (shadowCoord.w > 0.0) {
            shadowCoord.xyz /= shadowCoord.w;
        }

        if (shadowCoord.x >= 0.0 && shadowCoord.x <= 1.0 &&
            shadowCoord.y >= 0.0 && shadowCoord.y <= 1.0 &&
            shadowCoord.z >= 0.0 && shadowCoord.z <= 1.0) {

            float closestDepth = texture2DLod(s_gBufferShadowMap, shadowCoord.xy, 0.0).x;
            float currentDepth = shadowCoord.z;

            float bias = max(0.001 * (1.0 - dot(normal, lightDir)), 0.0002);

            if (currentDepth - bias > closestDepth) {
                shadow = 0.0; // В тени
            }

            vec2 borderNDC = abs(shadowCoord.xy - 0.5) * 2.0; // 0 в центре, 1 на самом краю
            float maxBorder = max(borderNDC.x, borderNDC.y);
        }
    }*/


    float shadow = 1.0;
    if (u_Brightness.a > 0.0) {
        // Карта теней (новая версия)
        vec4 shadowCoord0 = mul(u_shadowMatrix[0], vec4(worldPos, 1.0));
        vec4 shadowCoord1 = mul(u_shadowMatrix[1], vec4(worldPos, 1.0));
        vec4 shadowCoord2 = mul(u_shadowMatrix[2], vec4(worldPos, 1.0));

        int cascadeIndex = -1;
        vec4 shadowCoord = vec4(0.0, 0.0, 0.0, 0.0);

        // Отступ от края сектора (по X он в 3 раза меньше, чем по Y, так как ширина 3x)
        float padX = 0.02 / 3.0;
        float padY = 0.02;

        // Каскад 0: X в [0.0 .. 1/3]
        if (shadowCoord0.x > (0.0 + padX) && shadowCoord0.x < (0.333333 - padX) &&
            shadowCoord0.y > (0.0 + padY) && shadowCoord0.y < (1.0 - padY) &&
            shadowCoord0.z >= 0.0 && shadowCoord0.z <= 1.0) {
            cascadeIndex = 0;
            shadowCoord = shadowCoord0;
        } 
        // Каскад 1: X в [1/3 .. 2/3]
        else if (shadowCoord1.x > (0.333333 + padX) && shadowCoord1.x < (0.666667 - padX) &&
                 shadowCoord1.y > (0.0 + padY) && shadowCoord1.y < (1.0 - padY) &&
                 shadowCoord1.z >= 0.0 && shadowCoord1.z <= 1.0) {
            cascadeIndex = 1;
            shadowCoord = shadowCoord1;
        } 
        // Каскад 2: X в [2/3 .. 1.0]
        else if (shadowCoord2.x > 0.666667 && shadowCoord2.x < 1.0 &&
                 shadowCoord2.y > 0.0 && shadowCoord2.y < 1.0 &&
                 shadowCoord2.z >= 0.0 && shadowCoord2.z <= 1.0) {
            cascadeIndex = 2;
            shadowCoord = shadowCoord2;
        }

        if (cascadeIndex != -1) {
            float currentDepth = shadowCoord.z;

            float cascadeBiasScale = (cascadeIndex == 0) ? 1.0 : ((cascadeIndex == 1) ? 2.0 : 3.5);
            float bias = max(0.001 * (1.0 - dot(normal, lightDir)), 0.0002) * cascadeBiasScale;

            // Размер одного текселя в атласе (ширина 6144 = 2048 * 3, высота 2048)
            vec2 texelSize = vec2(1.0 / 6144.0, 1.0 / 2048.0);

            // Ограничиваем выборку рамками текущего каскада, чтобы не зацепить соседний сектор атласа
            float minX = float(cascadeIndex) / 3.0 + texelSize.x;
            float maxX = float(cascadeIndex + 1) / 3.0 - texelSize.x;

            float shadowSum = 0.0;
            for (int x = -1; x <= 1; ++x) {
                for (int y = -1; y <= 1; ++y) {
                    vec2 sampleUV = shadowCoord.xy + vec2(float(x), float(y)) * texelSize;
                    sampleUV.x = clamp(sampleUV.x, minX, maxX);
                    sampleUV.y = clamp(sampleUV.y, texelSize.y, 1.0 - texelSize.y);

                    float closestDepth = texture2DLod(s_gBufferShadowMap, sampleUV, 0.0).x;
                    shadowSum += (currentDepth - bias > closestDepth) ? 0.0 : 1.0;
                }
            }

            shadow = shadowSum / 9.0;
        }
    }




    
    finalLightPower = max(clamp(finalLightPower*ao*shadow, getA()*ao, 1.0), 0.0);

    vec3 diffuseComponent = finalLightPower * lightColor;

    // Тестовый блок: Specular
    vec3 specularComponent = vec3(0.0, 0.0, 0.0);

    if (/*diffuseFactor > 0.0 && */specularStrength > 0.0) {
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
        
        // 2-ой тестовый блок. ОТражение НЕБА
        // 1. Нужно получить способ посмотреть от объета, имея позицию и нормаль
        // 2. Это вообще практично?

        // Вообщем, если верить теории, мне нужен отраженный вектор
        vec3 reflectDir = reflect(viewDir, normalize(normal));
        vec4 clipSpace = mul(u_viewProj, vec4(reflectDir, 0.0));
        vec2 ndc = clipSpace.xy / clipSpace.w;
        vec2 fakeUV = ndc * 0.5 + 0.5;
        
        vec3 skySpec = getSkyColor(
            fakeUV, 
            reflectDir
        );

        //specularComponent= skySpec;
        specularComponent = (specFactor*skySpec + (specFactor * attenuation * diffuseFactor * lightColor))*ao;
    }
 
    return diffuseComponent + specularComponent;
}



// Финальный рендер
void main() {
    // v_texcoord0;
    
    float depth = texture2DLod(s_gBufferDepth, v_texcoord0, 0.0).x;
    vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    vec4 albedo = texture2DLod(s_gBufferAlbedo, v_texcoord0, 0.0);
    vec4 light = texture2DLod(s_gBufferLight, v_texcoord0, 0.0);
    vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);
    vec3 normal = normalize(texture2DLod(s_gBufferNormal, v_texcoord0, 0.0).xyz * 2.0 - 1.0);

    vec4 clipPos = vec4(v_texcoord0.x * 2.0 - 1.0, (1.0 - v_texcoord0.y) * 2.0 - 1.0, depth, 1.0);
    vec4 viewPosBuf = mul(u_invProj, clipPos);
    vec3 viewPos = viewPosBuf.xyz / viewPosBuf.w; 

    mat3 u_view_ = mat3(
        u_view[0].xyz,
        u_view[1].xyz,
        u_view[2].xyz
    );
    vec3 viewNormal = normalize(mul(u_view_, normal));
    
    // Тест: шейдер вообще хотябы выводится
    //gl_FragColor = vec4(1.0, 0.0, 0.0, 1.0);
    //return;

    // Тест: проверка матрицы
    //vec3 matrixTest = abs(u_proj[3].xyz);
    //gl_FragColor = light*vec4(matrixTest, 1.0);
    //return;
    
    // Тест: только альбедо
    //gl_FragColor = albedo;
    //return;

    // Тест: глубина
    //gl_FragColor = vec4(depth,depth,depth, 1.0);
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

    // Тест: AO
    //gl_FragColor = texture2DLod(s_gBufferAO, v_texcoord0, 0.0);
    //return;

    // Материал
    vec4 material = texture2DLod(s_gBufferMaterial, v_texcoord0, 0.0);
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
            solidColor = mix(solidColor, albedo.rgb, min(Emissive*2, 1.0));
        }

        float transparentAlpha = light.a; 
        finalColor.rgb = mix(solidColor, light.rgb, transparentAlpha);


        // Первый эффект: туман
        float fogFactor = 0.0;
        if (u_FogData.x > 0.0) {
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

    if (Emissive > 0.5) finalColor *= Emissive*2;
    gl_FragColor = finalColor;
}