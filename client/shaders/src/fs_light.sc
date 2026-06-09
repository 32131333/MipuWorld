$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo, 0);
SAMPLER2D(s_gBufferNormal, 1);
SAMPLER2D(s_gBufferDepth,  2);

// ИСПРАВЛЕНО: Все юниформы строго vec4, как в C++!
uniform vec4 u_lightPos;
uniform vec4 u_lightColor;
uniform vec4 u_lightRadius;

vec3 getPositionFromDepth(vec2 uv, float depth)
{
    vec4 clipPos = vec4(uv.x * 2.0 - 1.0, (1.0 - uv.y) * 2.0 - 1.0, depth, 1.0);
    
    vec4 viewPos = mul(u_invProj, clipPos);
    viewPos /= viewPos.w; 
    
    vec4 worldPos = mul(u_invView, viewPos);
    return worldPos.xyz;
}

void main()
{
    // 1. Получаем глубину. Если глубина равна 1.0 (или близка к ней) — это пустой фон!
    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    
    // Отсекаем пустой фон заднего плана, чтобы он не закрашивал экран мусором
    if (depth >= 0.999) {
        return; // Перестаем рисовать этот пиксель (останется фоновый цвет View 1)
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
    vec3 finalColor = albedo.rgb * lightColor * diffuseFactor * attenuation;

    // ТЕСТОВЫЙ ВЫВОД №1: Закомментируй строку ниже, если хочешь увидеть реальный свет.
    // Если оставить эту строку, ты увидишь чистые нормали ТОЛЬКО НА ОБЪЕКТАХ, а фон пропадет.
    // gl_FragColor = vec4(normal * 0.5 + 0.5, 1.0); return;

    // ТЕСТОВЫЙ ВЫВОД №2: Вывод чистого Альбедо объектов (без света), чтобы проверить G-буфер.
    // gl_FragColor = vec4(albedo.rgb, 1.0); return;

    gl_FragColor = vec4(finalColor, 1.0);
}