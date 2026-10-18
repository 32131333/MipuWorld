$input a_position, a_normal, a_texcoord0, a_indices, a_weight, i_data0, i_data1, i_data2, i_data3, i_data4

#include <bgfx_shader.sh>


uniform vec4 u_ScreenSize;
uniform vec4 u_MeshSkinningParams;
uniform mat4 u_MeshGlobalTransform;

SAMPLER2D(s_BoneInstancingMatricesMap, 4);

mat4 getBoneMatrix(int boneId, int instanceOffset)
{
    int row = instanceOffset + boneId;

    vec4 col0 = texelFetch(s_BoneInstancingMatricesMap, ivec2(0, row), 0);
    vec4 col1 = texelFetch(s_BoneInstancingMatricesMap, ivec2(1, row), 0);
    vec4 col2 = texelFetch(s_BoneInstancingMatricesMap, ivec2(2, row), 0);
    vec4 col3 = texelFetch(s_BoneInstancingMatricesMap, ivec2(3, row), 0);

    return mtxFromCols(col0, col1, col2, col3);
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


    bool hasSkinning = u_MeshSkinningParams.x;
    int skinningMaxIndices = int(u_MeshSkinningParams.y);


    vec4 localAnimatedPos = vec4(0.0, 0.0, 0.0, 0.0);
    mat3 boneRot;

    int instanceOffset = gl_InstanceID * skinningMaxIndices; 

    if (hasSkinning) {
        ivec4 boneIndices = ivec4(a_indices);
        vec4 weights = a_weight;

        mat4 boneTransform = getBoneMatrix(boneIndices.x, instanceOffset) * weights.x
                               + getBoneMatrix(boneIndices.y, instanceOffset) * weights.y
                               + getBoneMatrix(boneIndices.z, instanceOffset) * weights.z
                               + getBoneMatrix(boneIndices.w, instanceOffset) * weights.w;

        localAnimatedPos = mul(boneTransform, vec4(a_position, 1.0));

        boneRot = mat3(
            boneTransform[0].xyz,
            boneTransform[1].xyz,
            boneTransform[2].xyz
        );
    } else {
        localAnimatedPos = vec4(a_position, 1.0);
    }

    vec4 worldPos = mul(finalModelMatrix, localAnimatedPos);
    gl_Position = mul(u_viewProj, worldPos);
}