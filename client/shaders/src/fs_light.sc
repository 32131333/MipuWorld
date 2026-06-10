$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo, 0);
SAMPLER2D(s_gBufferNormal, 1);
SAMPLER2D(s_gBufferDepth,  2);

uniform vec4 u_lightPos;
uniform vec4 u_lightColor;
uniform vec4 u_lightRadius;

uniform vec4 u_skyColor;
uniform vec4 u_skyHorizonColor;

uniform vec4 u_FogData;
uniform vec4 u_FogColor;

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

    float verticalLook = pixelDir.y;

    float skyFactor = clamp(verticalLook, 0.0, 1.0);
    vec3 finalSkyColor = mix(u_skyColor.xyz, u_skyHorizonColor.xyz, 1-(pow(skyFactor, horizontFactor)));

    return finalSkyColor;  
}

void main()
{

    // 1. Получаем глубину. Если глубина равна 1.0 (или близка к ней) — это пустой фон!
    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    vec3 cameraPos = u_invView[3].xyz;
    
    if (depth >= 1) {
        if (u_skyColor.w == 0.0) {
            return;
        }
        
        gl_FragColor = vec4(getSkyColor(v_texcoord0, cameraPos), 1.0);
        return;
    }

    // 2. Считываем данные объектов
    vec4 albedo = texture2D(s_gBufferAlbedo, v_texcoord0);
    vec3 rawNormal = texture2D(s_gBufferNormal, v_texcoord0).xyz;
    
    // Восстанавливаем нормаль
    vec3 normal = normalize(rawNormal * 2.0 - 1.0);

    // 3. Восстанавливаем позицию пикселя в 3D мире
    vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);

    // 4. Расчет освещения (берем значения из .xyz и .x компонентов vec4 юниформ)
    vec3 lightPosition = u_lightPos.xyz;
    vec3 lightColor    = u_lightColor.rgb;
    float lightRadius  = u_lightRadius.x; 

    vec3 lightDir = lightPosition - worldPos;
    float distance = length(lightDir);
    lightDir = normalize(lightDir);

    float diffuseFactor = max(dot(normal, lightDir), 0.0);
    
    // Мягкое затухание света
    float attenuation = max(0.0, 1.0 - (distance / lightRadius));

    // Финальный расчет цвета
    vec3 finalColor = albedo.rgb * u_Brightness.x * max(lightColor * diffuseFactor * attenuation, u_Ambient.x);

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