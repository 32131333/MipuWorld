$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo,   0);
SAMPLER2D(s_gBufferNormal,   1);
SAMPLER2D(s_gBufferMaterial, 2);
SAMPLER2D(s_gBufferDepth,    3);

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

void main()
{

    // Если глубина равна 1.0 (или близка к ней) — это пустой фон!
    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    if (depth >= 1) {
        discard;
    }

    vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;


    // 2. Считываем данные объектов
    vec4 albedo = texture2D(s_gBufferAlbedo, v_texcoord0);
    vec3 rawNormal = texture2D(s_gBufferNormal, v_texcoord0).xyz;

    // Материал
    vec4 material = texture2D(s_gBufferMaterial, v_texcoord0);
    float Emissive = material.x;
    
    vec3 normal = normalize(rawNormal * 2.0 - 1.0);
    vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);


    // Достаём различные переменные
    vec3 lightPosition = u_lightPos.xyz;
    vec3 lightColor    = u_lightColor.rgb * u_lightColor.a;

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
            v_texcoord0,
            worldPos,
            normal
        );

        // Более слабая версия
        ao1 = mix(ao, 1.0, 0.75); 
    }

    finalLightPower = max(clamp(finalLightPower * ao1, u_Ambient.x*ao1, 1.0), Emissive);

    vec3 finalColor = albedo.rgb * (finalLightPower * lightColor);

    gl_FragData[0] = vec4(finalColor, 1.0);
}