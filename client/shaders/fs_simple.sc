$input v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>


uniform vec4 u_MeshParams;
uniform vec4 u_MeshEmissiveFactor;
SAMPLER2D(s_MeshTexture, 0);
SAMPLER2D(s_MeshMaterialMap, 1);
SAMPLER2D(s_MeshEmissiveMap, 3);

void main()
{
    vec4 albedo = v_color0;
    vec3 normal = normalize(v_normal);
    vec4 material = v_material0;

    if (u_MeshParams.x == 1.0) {
        albedo = texture2D(s_MeshTexture, v_texcoord0);
    }

    if (u_MeshParams.y == 1.0) {
        vec4 metallicRoughnessMap = texture2D(s_MeshMaterialMap, v_texcoord0);
        material.a = metallicRoughnessMap.g;
        material.g = metallicRoughnessMap.b;
        // metallicRoughnessMap.r является каналом для Ambient Occlusion, однако его уже негде применить в шейдере
    }

    if (u_MeshParams.a == 1.0) {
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
