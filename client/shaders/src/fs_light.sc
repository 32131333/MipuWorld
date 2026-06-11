$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo,   0);
SAMPLER2D(s_gBufferNormal,   1);
SAMPLER2D(s_gBufferMaterial, 2);
SAMPLER2D(s_gBufferDepth,    3);

uniform vec4 u_lightPos;
uniform vec4 u_lightColor;
uniform vec4 u_lightRadius;

uniform vec4 u_skyColor;
uniform vec4 u_skyHorizonColor;

uniform vec4 u_FogData;
uniform vec4 u_FogColor;

uniform vec4 u_Ambient;
uniform vec4 u_Brightness;

uniform vec4 u_LightParams; 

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


void main()
{

    // 1. Получаем глубину. Если глубина равна 1.0 (или близка к ней) — это пустой фон!
    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    vec3 cameraPos = u_invView[3].xyz;

    float lightType = u_LightParams.w;
    
    if (depth >= 1) {
        if (u_skyColor.w == 0.0) {
            return;
        }
        
        if (lightType == 1.0) {
            gl_FragColor = vec4(getSkyColor(v_texcoord0, cameraPos), 1.0);
        } else {
            gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        }
        // Наверное, создавать небо в шейдере света такая сама по себе идея, как я заметил
        return;
    }

    // 2. Считываем данные объектов
    vec4 albedo = texture2D(s_gBufferAlbedo, v_texcoord0);
    vec3 rawNormal = texture2D(s_gBufferNormal, v_texcoord0).xyz;

    // Материал
    vec4 material = texture2D(s_gBufferMaterial, v_texcoord0);
    // Достаем описания материалов
    float Emissive = material.x;
    
    // Восстанавливаем нормаль
    vec3 normal = normalize(rawNormal * 2.0 - 1.0);

    // 3. Восстанавливаем позицию пикселя в 3D мире
    vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);


    // Достаём различные переменные
    vec3 lightPosition = u_lightPos.xyz;
    vec3 lightColor    = u_lightColor.rgb * u_lightColor.a;
    //float lightRadius  = u_lightRadius.x; 


    vec3 lightDir = vec3(0.0, 0.0, 0.0);
    float attenuation = 0.0;

    if (lightType == 0.0) {
        // Точечный свет
        vec3 positionToLight = lightPosition - worldPos;
        float distance = length(positionToLight);
        
        lightDir = normalize(positionToLight);
        attenuation = max(0.0, 1.0 - (distance / u_lightRadius.x));
    }
    else if (lightType == 1.0) {
        // Солнечный / направленный
        lightDir = lightPosition;
        attenuation = u_LightParams.x * u_Brightness.x;
        // У солнце нету затухания
        // u_LightParams.x отвечает за то, работает ли солнце
        // В первый раз шейдер гарантированно срабатывает, чтобы хотябы что-то
        // u_lightPos здесь работает как направление к солнцу
    }
    else if (lightType == 2.0) {
        // Прожектор
        vec3 positionToLight = lightPosition - worldPos;
        float distance = length(positionToLight);
        
        lightDir = normalize(positionToLight);

        // Стандартное радиальное затухание (как у точечного)
        attenuation = max(0.0, 1.0 - (distance / u_lightRadius.x));

        // Ограничение конуса прожектора (направление берем из xyz компонентов параметров света)
        vec3 spotDirection = normalize(u_LightParams.xyz); 
        
        // Косинус угла между вектором от источника к пикселю (-lightDir) и направлением прожектора
        float currentCutoff = dot(-lightDir, spotDirection); 
        
        float innerCutoff = u_lightRadius.y;
        float outerCutoff = u_lightRadius.z;

        float spotIntensity = clamp((currentCutoff - outerCutoff) / (innerCutoff - outerCutoff), 0.0, 1.0);
        attenuation *= spotIntensity;
    }

    float diffuseFactor = max(dot(normal, lightDir), 0.0);


    //float distance = length(lightDir);
    //lightDir = normalize(lightDir);

    float finalLightPower = diffuseFactor * attenuation;
    if (lightType == 1.0) {
        finalLightPower = max(clamp(finalLightPower, u_Ambient.x, 1.0), Emissive);
    } else {
        finalLightPower = max(
            finalLightPower
                - Emissive
            , 0.0
        );
    };
    vec3 finalColor = albedo.rgb * (finalLightPower * lightColor);
    // Здесь был u_Ambient и u_Brightness, но я понял, что из-за них рендер сходил сума



    //if (u_FogData.x == 1.0) {
    //    vec3 fogColor = u_FogColor;
    //    if (u_FogColor.w == 0.0) {
    //        fogColor = getSkyColor(v_texcoord0, cameraPos);
    //    }
        
    //    float fogStart = u_FogData.y;
    //    float fogEnd = u_FogData.z;

    //    float fogDistance = length(worldPos - cameraPos);
    //    float fogFactor = clamp((fogEnd - fogDistance) / (fogEnd - fogStart), 0.0, 1.0);
    //    finalColor = mix(fogColor, finalColor, fogFactor);
    //}

    // ТЕСТОВЫЙ ВЫВОД №1: Закомментируй строку ниже, если хочешь увидеть реальный свет.
    // Если оставить эту строку, ты увидишь чистые нормали ТОЛЬКО НА ОБЪЕКТАХ, а фон пропадет.
    // gl_FragColor = vec4(normal * 0.5 + 0.5, 1.0); return;

    // ТЕСТОВЫЙ ВЫВОД №2: Вывод чистого Альбедо объектов (без света), чтобы проверить G-буфер.
    // gl_FragColor = vec4(albedo.rgb, 1.0); return;

    gl_FragColor = vec4(finalColor, 1.0);
}