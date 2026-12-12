$input a_position, a_normal, a_texcoord0, a_indices, a_weight, i_data0, i_data1, i_data2, i_data3, i_data4
$output v_position, v_color0, v_normal, v_texcoord0, v_material0

#include <bgfx_shader.sh>

SAMPLER2D(s_MeshNormalMap,             2);
SAMPLER2D(s_BoneInstancingMatricesMap, 4);
SAMPLER2DARRAY(s_MorphsPosTex,         5);
SAMPLER2DARRAY(s_MorphsNrmTex,         6);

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

    return mtxFromCols(col0, col1, col2, col3);
}

float getMorphWeight(int morphIndex, int weightsBaseRow)
{
    int row  = weightsBaseRow + (morphIndex >> 4);      // /16
    int x    = (morphIndex & 15) >> 2;                  // (morphIndex % 16) / 4
    int chan = morphIndex & 3;                          // % 4

    vec4 v = texelFetch(s_BoneInstancingMatricesMap, ivec2(x, row), 0);

    // эквивалентно v[chan], но без массива-индекса (безопаснее для ES/Vulkan)
    return chan == 0 ? v.x
         : chan == 1 ? v.y
         : chan == 2 ? v.z
         :             v.w;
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
    bool hasNormalMap = (params & (1u << 2u)) != 0u;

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


    
    bool hasSkinning = u_MeshSkinningParams.x > 0.0;
    bool hasMorphs = u_MeshSkinningParams.z > 0.0;
    int boneCount = int(u_MeshSkinningParams.y);
    int morphCount = int(u_MeshSkinningParams.w);

    int morphRows = (morphCount+15)/16;


    int instanceOffset = gl_InstanceID * (boneCount+morphRows);

    vec3 pos = a_position;
    vec3 nrm = a_normal;

    if (hasMorphs) {
        int weightsBaseRow = instanceOffset + boneCount;

        //pos += vec3(25.0,25.0,25.0);

        for (int k = 0; k < morphCount; ++k) {
            float w = getMorphWeight(k, weightsBaseRow);
            if (w == 0.0) continue;
            //float w = 1.0;


            pos += w * texelFetch(s_MorphsPosTex, ivec3(gl_VertexID, 0, k), 0).xyz;
            nrm += w * texelFetch(s_MorphsNrmTex, ivec3(gl_VertexID, 0, k), 0).xyz;
        }
    }


    vec4 localAnimatedPos = vec4(pos, 1.0);
    mat3 boneRot = mat3(
        vec3(0.0,0.0,0.0),
        vec3(0.0,0.0,0.0),
        vec3(0.0,0.0,0.0)
    );


    if (hasSkinning) {
        ivec4 boneIndices = ivec4(round(a_indices));
    
        boneIndices = clamp(boneIndices, ivec4(0.0, 0.0, 0.0, 0.0), ivec4(boneCount - 1,boneCount - 1,boneCount - 1,boneCount - 1));
    
        vec4 weights = a_weight;

        mat4 boneTransform = getBoneMatrix(boneIndices.x, instanceOffset) * weights.x
                           + getBoneMatrix(boneIndices.y, instanceOffset) * weights.y
                           + getBoneMatrix(boneIndices.z, instanceOffset) * weights.z
                           + getBoneMatrix(boneIndices.w, instanceOffset) * weights.w;

        localAnimatedPos = mul(boneTransform, vec4(pos, 1.0));

        //localAnimatedPos = mul(localAnimatedPos, mat4(0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0));

        boneRot = mat3(
            boneTransform[0].xyz,
            boneTransform[1].xyz,
            boneTransform[2].xyz
        );
    }

    vec4 worldPos = mul(finalModelMatrix, localAnimatedPos);
    
    vec4 a_pos = mul(u_viewProj, worldPos);
    gl_Position = a_pos;
    v_position = a_pos;

    
    if (hasNormalMap) {
        nrm = texture2DLod(s_MeshNormalMap, a_texcoord0, 0.0).xyz * 2.0 - 1.0;
    }

    if (hasSkinning) {
        nrm = mul(boneRot, nrm);
    }

    mat3 modelRot = mat3(
        finalModelMatrix[0].xyz,
        finalModelMatrix[1].xyz,
        finalModelMatrix[2].xyz
    );

    v_normal = normalize(mul(modelRot, nrm));


    v_texcoord0 = a_texcoord0;
    v_color0 = finalColor;
    v_material0 = vec4(emissive, roughness, specular, metalness);
}
