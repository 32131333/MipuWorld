$input a_position, a_normal, a_texcoord0, a_indices, a_weight, i_data0, i_data1, i_data2, i_data3, i_data4


#include <bgfx_shader.sh>


uniform vec4 u_ScreenSize;
uniform vec4 u_MeshSkinningParams;
uniform mat4 u_MeshGlobalTransform;

SAMPLER2D(s_BoneInstancingMatricesMap, 4);
SAMPLER2DARRAY(s_MorphsPosTex,         5);
SAMPLER2DARRAY(s_MorphsNrmTex,         6);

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
    int row  = weightsBaseRow + (morphIndex / 16);
    int x    = (morphIndex % 16) / 4;
    int chan = morphIndex % 4;

    vec4 v = texelFetch(s_BoneInstancingMatricesMap, ivec2(x, row), 0);

    // v[chan] на GLSL 4.x/sm5+ обычно работает, но для WebGL/ES надёжнее маска:
    vec4 mask = vec4(equal(ivec4(0,1,2,3), ivec4(chan,chan,chan,chan)));
    return dot(v, mask);
}

void main()
{
    // Более простая версия vs_simple.sc
    // Если требуется передача только вершин и позиций
    // Без нормалей, без материалов и без цвета

    mat4 modelMatrix = mtxFromCols(
        vec4(i_data0.xyz, 0.0), //  0,  1,  2,  3
        vec4(i_data1.xyz, 0.0), //  4,  5,  6,  7
        vec4(i_data2.xyz, 0.0), //  8,  9, 10, 11
        vec4(i_data3.xyz, 1.0)  // 12, 13, 14, 15
    );
    mat4 finalModelMatrix = mul(modelMatrix, u_MeshGlobalTransform);


    bool hasSkinning = u_MeshSkinningParams.x > 0.0;
    bool hasMorphs = u_MeshSkinningParams.z > 0.0;
    int boneCount = int(u_MeshSkinningParams.y);
    int morphCount = int(u_MeshSkinningParams.w);

    int morphRows = (morphCount+15)/16;


    int instanceOffset = gl_InstanceID * (boneCount+morphRows);

    vec3 pos = a_position;

    if (hasMorphs) {
        int weightsBaseRow = instanceOffset + boneCount;

        for (int k = 0; k < morphCount; ++k) {
            float w = getMorphWeight(k, weightsBaseRow);
            if (w == 0.0) continue;

            pos += w * texelFetch(s_MorphsPosTex, ivec3(gl_VertexID, 0, k), 0).xyz;
        }
    }


    vec4 localAnimatedPos = vec4(pos, 1.0);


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
    }

    vec4 worldPos = mul(finalModelMatrix, localAnimatedPos);
    gl_Position = mul(u_viewProj, worldPos);
}