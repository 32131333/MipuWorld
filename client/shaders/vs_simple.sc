$input a_position, a_normal, a_texcoord0, a_indices, a_weight, i_data0, i_data1, i_data2, i_data3, i_data4
$output v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>

SAMPLER2D(s_MeshNormalMap, 2);

SAMPLER2D(s_BoneInstancingMatricesMap, 4);

uniform vec4 u_color;
uniform vec4 u_Material; 
uniform vec4 u_ScreenSize;
uniform vec4 u_MeshParams;
uniform vec4 u_MeshSkinningParams;
uniform mat4 u_MeshGlobalTransform;


mat4 getBoneMatrix(int boneId, int instanceOffset)
{
    int row = instanceOffset + boneId;

    vec4 col0 = texelFetch(s_BoneInstancingMatricesMap, ivec2(0, row), 0);
    vec4 col1 = texelFetch(s_BoneInstancingMatricesMap, ivec2(1, row), 0);
    vec4 col2 = texelFetch(s_BoneInstancingMatricesMap, ivec2(2, row), 0);
    vec4 col3 = texelFetch(s_BoneInstancingMatricesMap, ivec2(3, row), 0);

    // Странно, но у языковых библиотек свои законы порядка матриц
#if BGFX_SHADER_LANGUAGE_HLSL
    return transpose(mat4(col0, col1, col2, col3));
#else
    return mat4(col0, col1, col2, col3);
#endif
}


void main()
{
    mat4 modelMatrix = mtxFromCols(
        vec4(i_data0.xyz, 0.0), //  0,  1,  2,  3
        vec4(i_data1.xyz, 0.0), //  4,  5,  6,  7
        vec4(i_data2.xyz, 0.0), //  8,  9, 10, 11
        vec4(i_data3.xyz, 1.0)  // 12, 13, 14, 15
    );
    mat4 finalModelMatrix = mul(modelMatrix, u_MeshGlobalTransform);

    float emissive;
    float roughness;
    float specular;
    float metalness;
    vec4 finalColor;

    /*uint packedBits = asuint(i_data3.w);
    uint packedBits1 = asuint(i_data2.w);*/
    
    if (u_ScreenSize.z == 0.0) {
        // Если без инстансинга(я записал параметр в u_ScreenSize.z)
        emissive   = u_Material.x;
        roughness  = u_Material.y;
        specular  = u_Material.z;
        metalness = u_Material.w;
        finalColor = u_color;
    } else {
        /*
        // packFloats(Emissive, Roughness, Specular, 1.0f)
        emissive  = float((packedBits >> 0u)  & 0xffu) / 255.0; // uR
        roughness = float((packedBits >> 8u)  & 0xffu) / 255.0; // uG
        specular  = float((packedBits >> 16u) & 0xffu) / 255.0; // uB
        // (packedBits >> 24u) — это Альфа (1.0f)

        // packFloats(Metalness, 0.0f, 0.0f, 1.0f)
        metalness = float((packedBits1 >> 0u) & 0xffu) / 255.0; // uR
        */

        // Другое решение
        emissive = i_data0.w;
        roughness = i_data1.w;
        specular = i_data2.w;
        metalness = i_data3.w;
        // На это задействуется меньше мощностей, так как не требует сувания битов и превращение в float
        // Но во всяком это решение провалится, если появятся другие ползунки 

        finalColor = i_data4;
    }


    
    bool hasSkinning = u_MeshSkinningParams.x;
    int skinningMaxIndices = round(u_MeshSkinningParams.y);


    vec4 localAnimatedPos = vec4(a_position, 1.0);;
    mat3 boneRot;

    int instanceOffset = gl_InstanceID * skinningMaxIndices; 

    if (hasSkinning) {
        ivec4 boneIndices = ivec4(round(a_indices));
    
        boneIndices = clamp(boneIndices, ivec4(0,0,0,0), ivec4(skinningMaxIndices - 1,skinningMaxIndices - 1,skinningMaxIndices - 1,skinningMaxIndices - 1));
    
        vec4 weights = a_weight;

        mat4 boneTransform = getBoneMatrix(boneIndices.x, instanceOffset) * weights.x
                           + getBoneMatrix(boneIndices.y, instanceOffset) * weights.y
                           + getBoneMatrix(boneIndices.z, instanceOffset) * weights.z
                           + getBoneMatrix(boneIndices.w, instanceOffset) * weights.w;

        localAnimatedPos = mul(boneTransform, vec4(a_position, 1.0));

        //localAnimatedPos = mul(localAnimatedPos, mat4(0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0));

        boneRot = mat3(
            boneTransform[0].xyz,
            boneTransform[1].xyz,
            boneTransform[2].xyz
        );
    }

    vec4 worldPos = mul(finalModelMatrix, localAnimatedPos);
    gl_Position = mul(u_viewProj, worldPos);


    /*
    mat3 normalMatrix = mat3(
        finalModelMatrix[0].xyz,
        finalModelMatrix[1].xyz,
        finalModelMatrix[2].xyz
    ); // bgsl не может в hlsl достать матрицу3x3 из матрицы4x4
    mat3 inverseTransposeNormal = transpose(inverseMat3(normalMatrix));

    Нестабильно

    */
    
    vec3 norm = a_normal;
    if (u_MeshParams.z == 1.0) {
        norm = texture2DLod(s_MeshNormalMap, a_texcoord0, 0.0).xyz * 2.0 - 1.0;
    }

    if (hasSkinning) {
        norm = mul(boneRot, norm);
    }

    mat3 modelRot = mat3(
        finalModelMatrix[0].xyz,
        finalModelMatrix[1].xyz,
        finalModelMatrix[2].xyz
    );

    v_normal = normalize(mul(modelRot, norm));


    v_texcoord0 = a_texcoord0;
    v_color0 = finalColor;
    v_material0 = vec4(emissive, roughness, specular, metalness);
}
