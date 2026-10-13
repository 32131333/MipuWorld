$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAO,    0);
SAMPLER2D(s_gBufferDepth, 1);

uniform vec4 u_ScreenSize;
uniform vec4 u_AOBLDir;

#define TEXEL_SIZE (vec2(1.0 / u_ScreenSize.x, 1.0 / u_ScreenSize.y))

float blurAO(vec2 uv, vec2 stepDir) {
    float centerDepth = texture2D(s_gBufferDepth, uv).r;
    float centerAO    = texture2D(s_gBufferAO, uv).r;
    
    float totalAO     = centerAO;
    float totalWeight = 1.0;
    
    for (int i = -2; i <= 2; ++i) {
        if (i == 0) continue;
        
        vec2 offsetUV   = uv + stepDir * float(i) * TEXEL_SIZE;
        float sampleDepth = texture2D(s_gBufferDepth, offsetUV).r;
        float sampleAO    = texture2D(s_gBufferAO, offsetUV).r;
        
        float depthDiff   = abs(centerDepth - sampleDepth);
        float weight      = exp(-depthDiff * 100.0);
        
        totalAO     += sampleAO * weight;
        totalWeight += weight;
    }
    
    return totalAO / totalWeight;
}

void main() {
    float ao = blurAO(v_texcoord0, u_AOBLDir.xy);
    //vec4 ao = texture2D(s_gBufferAO, v_texcoord0);
    gl_FragData[0] = vec4(ao, ao, ao, 1.0);
    //gl_FragData[0] = vec4(0.2, 0.0, 0.0, 1.0);
}