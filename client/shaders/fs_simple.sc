$input v_position, v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>


uniform vec4 u_MeshParams;
uniform vec4 u_MeshEmissiveFactor;
SAMPLER2D(s_MeshTexture, 0);
SAMPLER2D(s_MeshMaterialMap, 1);
SAMPLER2D(s_MeshEmissiveMap, 3);


SAMPLER2D(s_MipmapX2,  7);
SAMPLER2D(s_MipmapX4,  8);
SAMPLER2D(s_MipmapX8,  9);
SAMPLER2D(s_MipmapX16, 10);
uniform vec4 u_pixelSize;

void main()
{
    vec4 albedo = v_color0;
    vec3 normal = normalize(v_normal);
    vec4 material = v_material0;

    uint params = floatBitsToUint(u_MeshParams.x) & 0x007FFFFFu;
    /*
        enum MeshFlags : uint8_t {
            HasTexture = 1 << 0,
            HasMaterialMap = 1 << 1,
            HasNormalMap = 1 << 2,
            HasEmissiveMap = 1 << 3,
            HasTextureMipmaps = 1 << 4
        }; 
    */
    bool hasTexture = (params & (1u << 0u)) != 0u;
    bool hasMaterialMap = (params & (1u << 1u)) != 0u;
    bool hasNormalMap = (params & (1u << 2u)) != 0u;
    bool hasEmissiveMap = (params & (1u << 3u)) != 0u;
    bool hasTextureMipmaps = (params & (1u << 4u)) != 0u;

    if (hasTexture) {
        if (hasTextureMipmaps) {
            float z = v_position.z / v_position.w;
            float near = 0.1;
            float far = 248.0;

#if BGFX_SHADER_LANGUAGE_GLSL
            z = z * 0.5 + 0.5;
#endif

            float linearDepth = (near * far) / (far - z * (far - near));

            float startDistance = 8.0; 
            float maxMipLevel = 4.0;

            float mipFloat = clamp(log2(max(linearDepth / startDistance, 1.0)), 0.0, maxMipLevel);
            int mipLevel = int(floor(mipFloat));
        
            // Дробная часть (от 0.0 до 1.0) для плавного перехода между уровнями
            float blend = fract(mipFloat); 

            // Читаем только нужные текстуры (максимум 2 на границе перехода)
            if (mipLevel == 0) {
                vec4 tex0 = texture2D(s_MeshTexture, v_texcoord0);
                vec4 tex1 = texture2D(s_MipmapX2, v_texcoord0);
                albedo = mix(tex0, tex1, smoothstep(0.7, 1.0, blend)); // Плавный переход в конце зоны
            } 
            else if (mipLevel == 1) {
                vec4 tex1 = texture2D(s_MipmapX2, v_texcoord0);
                vec4 tex2 = texture2D(s_MipmapX4, v_texcoord0);
                albedo = mix(tex1, tex2, smoothstep(0.7, 1.0, blend));
            } 
            else if (mipLevel == 2) {
                vec4 tex2 = texture2D(s_MipmapX4, v_texcoord0);
                vec4 tex3 = texture2D(s_MipmapX8, v_texcoord0);
                albedo = mix(tex2, tex3, smoothstep(0.7, 1.0, blend));
            } 
            else if (mipLevel == 3) {
                vec4 tex3 = texture2D(s_MipmapX8, v_texcoord0);
                vec4 tex4 = texture2D(s_MipmapX16, v_texcoord0);
                albedo = mix(tex3, tex4, smoothstep(0.7, 1.0, blend));
            } 
            else {
                albedo = texture2D(s_MipmapX16, v_texcoord0);
            }
        } else {
            albedo = texture2D(s_MeshTexture, v_texcoord0);
        }
    }

    if (hasMaterialMap) {
        vec4 metallicRoughnessMap = texture2D(s_MeshMaterialMap, v_texcoord0);
        material.a = metallicRoughnessMap.g;
        material.g = metallicRoughnessMap.b;
        // metallicRoughnessMap.r является каналом для Ambient Occlusion, однако его уже негде применить в шейдере
    }

    if (hasEmissiveMap) {
        // Если используется карта свечения(emissive) вопреки стандартному ползунку
        vec3 emissiveCol = texture2D(s_MeshEmissiveMap, v_texcoord0).rgb * u_MeshEmissiveFactor.rgb;
        albedo.rgb += emissiveCol * material.r;

        // Меняем ползунок эмиссива
        // Считаем интенсивность текущего пикселя кастомного меша
        float currentMeshEmissive = max(emissiveCol.r, max(emissiveCol.g, emissiveCol.b));

        // material.r является глобальным множителем
        material.r *= currentMeshEmissive; 
    }

    gl_FragData[0] = albedo;
    gl_FragData[1] = vec4(normal * 0.5 + 0.5, 1.0);
    gl_FragData[2] = material;
}
