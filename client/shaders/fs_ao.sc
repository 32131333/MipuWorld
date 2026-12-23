$input v_texcoord0

#include <bgfx_shader.sh>



SAMPLER2D(s_gBufferNormal,    0);
SAMPLER2D(s_gBufferDepth,     1);
SAMPLER2D(s_BlueNoise,        2);

uniform vec4 u_BlueNoiseSize;



vec3 getPositionFromDepth(vec2 uv, float depth)
{
    vec4 clipPos = vec4(uv.x * 2.0 - 1.0, (1.0 - uv.y) * 2.0 - 1.0, depth, 1.0);
    
    vec4 viewPos = mul(u_invProj, clipPos);
    viewPos /= viewPos.w; 
    
    vec4 worldPos = mul(u_invView, viewPos);
    return worldPos.xyz;
}

// AO
#if BGFX_SHADER_LANGUAGE_GLSL
vec3 samples[16] = vec3[](
    vec3( 0.5381, 0.1856, 0.4319),
    vec3( 0.1379, 0.5462, 0.3187),
    vec3(-0.2451, -0.3746, 0.6220),
    vec3( 0.3746, -0.2451, 0.7218),
    vec3(-0.5462, -0.1379, 0.5590),
    vec3(-0.1856, 0.5381, 0.4763),
    vec3( 0.4319, -0.5381, 0.4745),
    vec3(-0.4319, 0.2451, 0.6400),
    vec3( 0.0821, 0.3241, 0.1244),
    vec3(-0.1284, -0.1542, 0.2851),
    vec3( 0.2311,  0.1141, 0.8541),
    vec3(-0.1141,  0.4121, 0.3652),
    vec3( 0.3652, -0.1211, 0.1478),
    vec3(-0.4121, -0.2311, 0.5541),
    vec3( 0.1478,  0.3652, 0.2311),
    vec3(-0.2311,  0.1478, 0.4121)
);
#else 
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
#endif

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



vec2 clipToUV(vec2 clipXY) {
#if BGFX_SHADER_LANGUAGE_GLSL
    return clipXY * 0.5 + 0.5;
#else
    return vec2(clipXY.x * 0.5 + 0.5, -clipXY.y * 0.5 + 0.5);
#endif
}

vec2 uvToClip(vec2 uv) {
#if BGFX_SHADER_LANGUAGE_GLSL
    return uv * 2.0 - 1.0;
#else
    return vec2(uv.x * 2.0 - 1.0, (1.0 - uv.y) * 2.0 - 1.0);
#endif
}

float makeOcclusion(vec3 fragPos, vec3 viewNormal, vec2 uv) {
    const int kernelSize = 16;

    float radius    = 0.8; // Ширина ореола тени (0.4 - 0.8)
    float intensity = 1.5; // Множитель силы (2.0 - 3.5)
    float power     = 1.0; // Контрастность: 1.0 = линейно, 2.0+ = сочные тёмные стыки

    // Положительный bias с учётом потери точности на большой дистанции
    float dynamicBias = 0.02 + abs(fragPos.z) * 0.003; // Микро-порог (чем МЕНЬШЕ, тем ближе тень к щели)


    vec2 screenPos = uv * u_viewRect.zw;
    vec2 noiseUV = screenPos / u_BlueNoiseSize.xy;
    float blueNoise = texture2D(s_BlueNoise, noiseUV).r;
    float angle = blueNoise * 6.28318530718;
    vec3 randDir = vec3(cos(angle), sin(angle), 0.0);


    vec3 tangent = normalize(randDir - viewNormal * dot(randDir, viewNormal));
    vec3 bitangent = cross(viewNormal, tangent);

    float occlusion = 0.0;

    for (int i = 0; i < kernelSize; i += 1) {
        vec3 s = samples[i];
        vec3 sampleOffset = tangent * s.x + bitangent * s.y + viewNormal * s.z;
        vec3 samplePos = fragPos + sampleOffset * radius;

        vec4 offset = mul(u_proj, vec4(samplePos, 1.0));
        if (abs(offset.w) < 0.0001) continue;
        offset.xyz /= offset.w;

        vec2 sampleUV = clipToUV(offset.xy);
        if (sampleUV.x < 0.0 || sampleUV.x > 1.0 || sampleUV.y < 0.0 || sampleUV.y > 1.0) {
            continue;
        }

        float rawDepth = texture2D(s_gBufferDepth, sampleUV).x;
        if (rawDepth >= 0.9999) {
            continue;
        }

        vec4 clipPos = vec4(uvToClip(sampleUV), rawDepth, 1.0);
        vec4 sceneViewPos = mul(u_invProj, clipPos);
        sceneViewPos /= sceneViewPos.w;

        // Right-Handed: камера смотрит вдоль -Z, поэтому дистанция = -z
        float distScene  = -sceneViewPos.z;
        float distSample = -samplePos.z;

        float isOccluded = (distScene < distSample - dynamicBias) ? 1.0 : 0.0;
        float rangeCheck = smoothstep(0.0, 1.0, radius / max(abs(distScene - distSample), 0.0001));

        occlusion += isOccluded * rangeCheck;
    }

    float occNormalized = (occlusion / float(kernelSize)) * intensity;
    float factor = clamp(1.0 - occNormalized, 0.0, 1.0);

    return pow(factor, power);
}


void main() {
    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);
    vec3 normal = normalize(texture2D(s_gBufferNormal, v_texcoord0).xyz * 2.0 - 1.0);

    vec4 clipPos = vec4(v_texcoord0.x * 2.0 - 1.0, (1.0 - v_texcoord0.y) * 2.0 - 1.0, depth, 1.0);
    vec4 viewPosBuf = mul(u_invProj, clipPos);
    vec3 viewPos = viewPosBuf.xyz / viewPosBuf.w; 

    vec3 viewNormal = normalize(mul(u_view, vec4(normal, 0.0)).xyz);

    float ao = makeOcclusion(viewPos, viewNormal, v_texcoord0);
    gl_FragData[0] = vec4(
        ao,0.0,0.0,
        1.0
    );
}