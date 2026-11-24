$input v_texcoord0

#include <bgfx_shader.sh>



SAMPLER2D(s_gBufferNormal,    0);
SAMPLER2D(s_gBufferDepth,     1);
SAMPLER2D(s_BlueNoise,        2);

uniform vec4 u_BlueNoiseSize;

// ШЕЙДЕР НЕ РАБОТАЕТ
// ЗАМЕСТО ЧЕГО-ЛИБО В ТЕКСТУРУ ПАДАЕТ vec4(1.0, 0.0, 0.0, 1.0)
// НАДО ВЫЯСНИТЬ ПОЧЕМУ
// что примечательно, в финальном шейдере при рендере ТОЛЬКО ТЕКСТУРЫ AO видны очертания геометрии, хотя не должна,
// она не имеет никакой закономерности, вообще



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


float makeOcclusion(vec3 fragPos, vec3 viewNormal, vec2 uv) {
    /*if (dot(viewNormal, -fragPos) < 0.0) {
        viewNormal = -viewNormal;
    }*/

    const int kernelSize = 16;

    float radius    = 0.8;   // Ширина ореола тени (0.4 - 0.8)
    float bias      = 0.05; // Микро-порог (чем МЕНЬШЕ, тем ближе тень к щели)
    float intensity = 1.5;   // Множитель силы (2.0 - 3.5)
    float power     = 1.5;   // Контрастность: 1.0 = линейно, 2.0+ = сочные тёмные стыки


    //float an = fract(blueNoise + u_ScreenSize.w*0.618339887498949);
    //float angle = an * 6.28318530718; //getIGN(screenPos);

    vec2 screenPos = uv * u_viewRect.zw;
    vec2 noiseUV = screenPos / u_BlueNoiseSize.xy;
    float blueNoise = texture2D(s_BlueNoise, noiseUV).r;
    float angle = blueNoise * 6.28318530718;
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
        
        float distScene  = -sceneViewPos.z;
        float distSample = -samplePos.z;
        float isOccluded = (distScene < distSample - bias) ? 1.0 : 0.0;

        float distBetween = length(sceneViewPos.xyz - fragPos);
        float rangeCheck = smoothstep(radius, 0.0, distBetween);

        occlusion += isOccluded * rangeCheck;
    }
    
    float occNormalized = (occlusion / float(kernelSize)) * intensity;
    float factor = clamp(1.0 - occNormalized, 0.0, 1.0);
    
    return pow(factor, power);
}


void main() {
    //vec2 noiseUV = v_texcoord0 / u_BlueNoiseSize.xy;
    //gl_FragData[0] = texture2D(s_BlueNoise, noiseUV);
    //return;

    float depth = texture2D(s_gBufferDepth, v_texcoord0).x;
    vec3 cameraPos = mul(u_invView, vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    vec3 worldPos = getPositionFromDepth(v_texcoord0, depth);
    vec3 normal = normalize(texture2D(s_gBufferNormal, v_texcoord0).xyz * 2.0 - 1.0);

    vec4 clipPos = vec4(v_texcoord0.x * 2.0 - 1.0, (1.0 - v_texcoord0.y) * 2.0 - 1.0, depth, 1.0);
    vec4 viewPosBuf = mul(u_invProj, clipPos);
    vec3 viewPos = viewPosBuf.xyz / viewPosBuf.w; 

    mat3 u_view_ = mat3(
        u_view[0].xyz,
        u_view[1].xyz,
        u_view[2].xyz
    );
    vec3 viewNormal = normalize(mul(u_view_, normal));

    float ao = makeOcclusion(viewPos, viewNormal, v_texcoord0);
    gl_FragData[0] = vec4(
        ao,0.0,0.0,
        1.0
    );
    //gl_FragData[0] = texture2D(s_BlueNoise, v_texcoord0);
    //gl_FragData[0] = vec4(0.0,0.0,0.0,1.0);
    /*gl_FragData[0] = vec4(
        texture2D(s_BlueNoise, v_texcoord0).r,
        0.0, 0.0, 1.0
    );*/
}