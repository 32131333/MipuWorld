#pragma once

#include <bgfx/bgfx.h>
#include <bx/bx.h>

int halfWidth, halfHeight;

bgfx::UniformHandle u_color = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_lightDir = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_Ambient = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_Brightness = BGFX_INVALID_HANDLE;
//bgfx::UniformHandle u_FogEnabled = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_lightPos = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_lightColor = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_lightRadius = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_lightParams = BGFX_INVALID_HANDLE;

bgfx::UniformHandle s_gBufferAlbedo = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_gBufferNormal = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_gBufferDepth = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_gBufferMaterial = BGFX_INVALID_HANDLE;

bgfx::UniformHandle s_gBufferLight = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_gBufferShadowMap = BGFX_INVALID_HANDLE;

bgfx::UniformHandle s_gBufferAO = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_shadowMatrix = BGFX_INVALID_HANDLE;

bgfx::UniformHandle s_MeshTexture = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_MeshMaterialMap = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_MeshNormalMap = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_MeshEmissiveMap = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_MeshEmissiveFactor = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_MeshParams = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_MeshSkinningParams = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_MeshGlobalTransform = BGFX_INVALID_HANDLE;

bgfx::UniformHandle s_BlueNoise = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_BlueNoiseSize = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_AOBLDir = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_SkyColor = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_SkyHorizonColor = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_morningMidnightCol = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_FogData = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_FogColor = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_Material = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_ScreenSize = BGFX_INVALID_HANDLE;

bgfx::UniformHandle s_BoneInstancingMatricesMap = BGFX_INVALID_HANDLE;

bgfx::UniformHandle u_pixelSize = BGFX_INVALID_HANDLE;

bgfx::UniformHandle s_MorphsPosTex = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_MorphsNrmTex = BGFX_INVALID_HANDLE;

bgfx::TextureHandle gBufferTextures[4] = {
    // Размер и высота достается в основном цикле
    BGFX_INVALID_HANDLE, BGFX_INVALID_HANDLE, BGFX_INVALID_HANDLE, BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBuffer = BGFX_INVALID_HANDLE;

bgfx::TextureHandle gBufferLightTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferLight = BGFX_INVALID_HANDLE;

bgfx::FrameBufferHandle gBufferAO = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferAOTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferAOBL = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferAOBLTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferAOBL1 = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferAOBL1Textures[1] = {
    BGFX_INVALID_HANDLE
};

bgfx::TextureHandle gBufferTransparencyTextures[2] = {
    BGFX_INVALID_HANDLE, BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferTransparency = BGFX_INVALID_HANDLE;

bgfx::TextureHandle gBufferShadowMapTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferShadowMap = BGFX_INVALID_HANDLE;

bgfx::FrameBufferHandle gBufferPost = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferPostTextures[1] = {
    BGFX_INVALID_HANDLE
};


bgfx::FrameBufferHandle gBufferBrightPass = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferBrightPassTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferDownSamplePass = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferDownSamplePassTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferUpSamplePass = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferUpSamplePassTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferBlurBlumPass = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferBlurBlumPassTextures[1] = {
    BGFX_INVALID_HANDLE
};
bgfx::FrameBufferHandle gBufferBlurBlumPass1 = BGFX_INVALID_HANDLE;
bgfx::TextureHandle gBufferBlurBlumPass1Textures[1] = {
    BGFX_INVALID_HANDLE
};


bgfx::TextureHandle NoTextureFallback = BGFX_INVALID_HANDLE;


void destroyFB(bgfx::FrameBufferHandle& fb) {
    if (bgfx::isValid(fb)) {
        bgfx::destroy(fb);
        fb = BGFX_INVALID_HANDLE;
    }
}

void updateGBuffer(int width, int height) {
    halfWidth = width * 0.5;
    halfHeight = height * 0.5;


    destroyFB(gBufferTransparency);
    destroyFB(gBuffer);
    destroyFB(gBufferLight);
    destroyFB(gBufferAO);
    destroyFB(gBufferPost);
    destroyFB(gBufferBrightPass);
    destroyFB(gBufferAOBL);
    destroyFB(gBufferAOBL1);
    destroyFB(gBufferDownSamplePass);
    destroyFB(gBufferBlurBlumPass);
    destroyFB(gBufferBlurBlumPass1);
    destroyFB(gBufferUpSamplePass);

    // Текстурные флаги: для MRT буферов важен корректный сэмпл
    uint64_t textureFlags = BGFX_TEXTURE_RT | BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
    uint64_t linearFlags  = BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;

    gBufferTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA8, textureFlags); // Альбедо
    gBufferTextures[1] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA8, textureFlags); // Нормали
    gBufferTextures[2] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags); // Описание материала
    gBufferTextures[3] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::D32F, textureFlags); 

    // Формат глубины - вот изза чего не работал бэкенд Vulkan

    gBufferLightTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F,  textureFlags);

    gBufferTransparencyTextures[0] = gBufferLightTextures[0];
    gBufferTransparencyTextures[1] = gBufferTextures[3];

    gBufferAOTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::R16F, linearFlags);
    gBufferAOBLTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::R16F, linearFlags);
    gBufferAOBL1Textures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::R16F, linearFlags);


    gBufferPostTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags);

    gBufferBrightPassTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags);
    gBufferDownSamplePassTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::RGBA16F, linearFlags);
    gBufferUpSamplePassTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags);
    gBufferBlurBlumPassTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::RGBA16F, linearFlags);
    gBufferBlurBlumPass1Textures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::RGBA16F, linearFlags);


    gBuffer               = bgfx::createFrameBuffer(4, gBufferTextures,               true);
    gBufferLight          = bgfx::createFrameBuffer(1, gBufferLightTextures,          true);
    gBufferTransparency   = bgfx::createFrameBuffer(2, gBufferTransparencyTextures,   false); // Текстуры идут чужие
    gBufferAO             = bgfx::createFrameBuffer(1, gBufferAOTextures,             true);
    gBufferAOBL           = bgfx::createFrameBuffer(1, gBufferAOBLTextures,           true);
    gBufferAOBL1          = bgfx::createFrameBuffer(1, gBufferAOBL1Textures,          true);
    gBufferPost           = bgfx::createFrameBuffer(1, gBufferPostTextures,           true);
    gBufferBrightPass     = bgfx::createFrameBuffer(1, gBufferBrightPassTextures,     true);
    gBufferDownSamplePass = bgfx::createFrameBuffer(1, gBufferDownSamplePassTextures, true);
    gBufferUpSamplePass   = bgfx::createFrameBuffer(1, gBufferUpSamplePassTextures,   true);
    gBufferBlurBlumPass   = bgfx::createFrameBuffer(1, gBufferBlurBlumPassTextures,   true);
    gBufferBlurBlumPass1  = bgfx::createFrameBuffer(1, gBufferBlurBlumPass1Textures,  true);



    static bool once = false;
    if (!once) {
        once = true;
        gBufferShadowMapTextures[0] = bgfx::createTexture2D(2048*3, 2048, false, 3, bgfx::TextureFormat::D32F, textureFlags); 
        gBufferShadowMap = bgfx::createFrameBuffer(1, gBufferShadowMapTextures, false);



        const uint8_t fallbackbuff[4] = {
            255, 0, 0, 255
        };
        NoTextureFallback = bgfx::createTexture2D(
            1, 1, false, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_NONE,
            bgfx::copy(fallbackbuff, sizeof(fallbackbuff))
        );


        // Единождая проверка на то, что буферы и текстуры валидны
        #define IS_VALID(VAR) std::cout << "\n - " << #VAR << ":" << (bgfx::isValid(VAR) ? " OK" : " !!!!! NOT OK !!!!!")
        std::cout << "\n\n\n Frame buffers & textures validation one time check";

        std::cout << "\n\nFBuffers:";
        IS_VALID(gBufferTransparency);
        IS_VALID(gBuffer);
        IS_VALID(gBufferLight);
        IS_VALID(gBufferAO);
        IS_VALID(gBufferPost);
        IS_VALID(gBufferBrightPass);
        IS_VALID(gBufferAOBL);
        IS_VALID(gBufferAOBL1);
        IS_VALID(gBufferDownSamplePass);
        IS_VALID(gBufferBlurBlumPass);
        IS_VALID(gBufferBlurBlumPass1);
        IS_VALID(gBufferUpSamplePass);
        IS_VALID(gBufferShadowMap);

        std::cout << "\n\nTextures:";
        IS_VALID(gBufferTextures[0]);
        IS_VALID(gBufferTextures[1]);
        IS_VALID(gBufferTextures[2]);
        IS_VALID(gBufferTextures[3]);
        IS_VALID(gBufferLightTextures[0]);
        IS_VALID(gBufferAOTextures[0]);
        IS_VALID(gBufferAOBLTextures[0]);
        IS_VALID(gBufferAOBL1Textures[0]);
        IS_VALID(gBufferPostTextures[0]);
        IS_VALID(gBufferBrightPassTextures[0]);
        IS_VALID(gBufferDownSamplePassTextures[0]);
        IS_VALID(gBufferUpSamplePassTextures[0]);
        IS_VALID(gBufferBlurBlumPassTextures[0]);
        IS_VALID(gBufferBlurBlumPass1Textures[0]);
        IS_VALID(gBufferShadowMapTextures[0]);
        IS_VALID(NoTextureFallback);

        std::cout << "\n\n\n" << std::endl;

        #undef IS_VALID
    }
}

void initializeUniformHandle() {
    // После инициализации bgfx
    u_color = bgfx::createUniform("u_color", bgfx::UniformType::Vec4);
    u_lightDir = bgfx::createUniform("u_lightDir", bgfx::UniformType::Vec4);
    u_Ambient = bgfx::createUniform("u_Ambient", bgfx::UniformType::Vec4);
    u_Brightness = bgfx::createUniform("u_Brightness", bgfx::UniformType::Vec4);
    //u_FogEnabled = bgfx::createUniform("u_FogEnabled", bgfx::UniformType::Bool);

    u_lightPos   = bgfx::createUniform("u_lightPos", bgfx::UniformType::Vec4);
    u_lightColor = bgfx::createUniform("u_lightColor", bgfx::UniformType::Vec4);
    u_lightRadius= bgfx::createUniform("u_lightRadius", bgfx::UniformType::Vec4);
    u_lightParams = bgfx::createUniform("u_LightParams", bgfx::UniformType::Vec4);

    s_gBufferAlbedo = bgfx::createUniform("s_gBufferAlbedo", bgfx::UniformType::Sampler);
    s_gBufferNormal = bgfx::createUniform("s_gBufferNormal", bgfx::UniformType::Sampler);
    s_gBufferDepth  = bgfx::createUniform("s_gBufferDepth",  bgfx::UniformType::Sampler);
    s_gBufferMaterial = bgfx::createUniform("s_gBufferMaterial",  bgfx::UniformType::Sampler);

    s_gBufferLight = bgfx::createUniform("s_gBufferLight",  bgfx::UniformType::Sampler);
    s_gBufferShadowMap = bgfx::createUniform("s_gBufferShadowMap",  bgfx::UniformType::Sampler);

    s_gBufferAO = bgfx::createUniform("s_gBufferAO",  bgfx::UniformType::Sampler);

    u_shadowMatrix = bgfx::createUniform("u_shadowMatrix", bgfx::UniformType::Mat4, 3);

    s_MeshTexture = bgfx::createUniform("s_MeshTexture",  bgfx::UniformType::Sampler);
    s_MeshMaterialMap = bgfx::createUniform("s_MeshMaterialMap",  bgfx::UniformType::Sampler);
    s_MeshNormalMap = bgfx::createUniform("s_MeshNormalMap",  bgfx::UniformType::Sampler);
    s_MeshEmissiveMap = bgfx::createUniform("s_MeshEmissiveMap",  bgfx::UniformType::Sampler);
    u_MeshEmissiveFactor = bgfx::createUniform("u_MeshEmissiveFactor", bgfx::UniformType::Vec4);
    u_MeshParams = bgfx::createUniform("u_MeshParams", bgfx::UniformType::Vec4);
    u_MeshSkinningParams = bgfx::createUniform("u_MeshSkinningParams", bgfx::UniformType::Vec4);
    u_MeshGlobalTransform = bgfx::createUniform("u_MeshGlobalTransform", bgfx::UniformType::Mat4);

    s_BlueNoise = bgfx::createUniform("s_BlueNoise",  bgfx::UniformType::Sampler);
    u_BlueNoiseSize = bgfx::createUniform("u_BlueNoiseSize", bgfx::UniformType::Vec4);

    u_SkyColor = bgfx::createUniform("u_skyColor", bgfx::UniformType::Vec4);
    u_SkyHorizonColor = bgfx::createUniform("u_skyHorizonColor", bgfx::UniformType::Vec4);
    u_morningMidnightCol = bgfx::createUniform("u_morningMidnightCol", bgfx::UniformType::Vec4);

    u_FogData = bgfx::createUniform("u_FogData", bgfx::UniformType::Vec4);
    u_FogColor = bgfx::createUniform("u_FogColor", bgfx::UniformType::Vec4);

    u_Material = bgfx::createUniform("u_Material", bgfx::UniformType::Vec4);

    u_ScreenSize = bgfx::createUniform("u_ScreenSize", bgfx::UniformType::Vec4);

    s_BoneInstancingMatricesMap = bgfx::createUniform("s_BoneInstancingMatricesMap",  bgfx::UniformType::Sampler);

    u_AOBLDir = bgfx::createUniform("u_AOBLDir", bgfx::UniformType::Vec4);

    u_pixelSize = bgfx::createUniform("u_pixelSize", bgfx::UniformType::Vec4);

    s_MorphsPosTex = bgfx::createUniform("s_MorphsPosTex",  bgfx::UniformType::Sampler);
    s_MorphsNrmTex = bgfx::createUniform("s_MorphsNrmTex",  bgfx::UniformType::Sampler);
}