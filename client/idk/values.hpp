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


// Сэмплеры мипмапов
bgfx::UniformHandle s_MipmapX2 = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_MipmapX4 = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_MipmapX8 = BGFX_INVALID_HANDLE;
bgfx::UniformHandle s_MipmapX16 = BGFX_INVALID_HANDLE;

void updateGBuffer(int width, int height) {
    halfWidth = width * 0.5;
    halfHeight = height * 0.5;
    if (gBuffer.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBuffer);
    }
    if (gBufferLight.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferLight);
    }
    if (gBufferTransparency.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferTransparency);
    }
    for(int i = 0; i < 4; ++i) {
        if (gBufferTextures[i].idx != bgfx::kInvalidHandle) {
            bgfx::destroy(gBufferTextures[i]);
            gBufferTextures[i].idx = bgfx::kInvalidHandle;
        }
    }
    if (gBufferLightTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferLightTextures[0]);
        gBufferLightTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferAOTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferAOTextures[0]);
        gBufferAOTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferAOBLTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferAOBLTextures[0]);
        gBufferAOBLTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferAOBL1Textures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferAOBL1Textures[0]);
        gBufferAOBL1Textures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferPostTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferPostTextures[0]);
        gBufferPostTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferBrightPassTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferBrightPassTextures[0]);
        gBufferBrightPassTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferDownSamplePassTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferDownSamplePassTextures[0]);
        gBufferDownSamplePassTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferUpSamplePassTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferUpSamplePassTextures[0]);
        gBufferUpSamplePassTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferBlurBlumPassTextures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferBlurBlumPassTextures[0]);
        gBufferBlurBlumPassTextures[0].idx = bgfx::kInvalidHandle;
    }
    if (gBufferBlurBlumPass1Textures[0].idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferBlurBlumPass1Textures[0]);
        gBufferBlurBlumPass1Textures[0].idx = bgfx::kInvalidHandle;
    }
    
    // Емаааа что я забыть освободить
    if (gBufferAO.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferAO);
    }
    if (gBufferPost.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferPost);
    }
    if (gBufferBrightPass.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferBrightPass);
    }
    if (gBufferAOBL.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferAOBL);
    }
    if (gBufferAOBL1.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferAOBL1);
    }
    if (gBufferDownSamplePass.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferDownSamplePass);
    }
    if (gBufferBlurBlumPass.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferBlurBlumPass);
    }
    if (gBufferBlurBlumPass1.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferBlurBlumPass1);
    }
    if (gBufferUpSamplePass.idx != bgfx::kInvalidHandle) {
        bgfx::destroy(gBufferUpSamplePass);
    }


    // Текстурные флаги: для MRT буферов важен корректный сэмпл
    uint64_t textureFlags = BGFX_TEXTURE_RT | BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT;
    uint64_t depthTextureFlags = BGFX_TEXTURE_RT | BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT; 
    uint64_t textureFlagsWithoutMinPoint = BGFX_TEXTURE_RT | BGFX_SAMPLER_MIN_ANISOTROPIC;


    gBufferTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA8, textureFlags); // Альбедо
    gBufferTextures[1] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA8, textureFlags); // Нормали
    gBufferTextures[2] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags); // Описание материала
    gBufferTextures[3] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::D24S8, depthTextureFlags); 

    gBufferLightTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F,  textureFlags);
    //gBufferLightTextures[1] = gBufferTextures[3];

    gBufferTransparencyTextures[0] = gBufferLightTextures[0];
    gBufferTransparencyTextures[1] = gBufferTextures[3];

    gBufferAOTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::R8, textureFlagsWithoutMinPoint);
    gBufferAOBLTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::R8, textureFlagsWithoutMinPoint);
    gBufferAOBL1Textures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::R8, textureFlagsWithoutMinPoint);


    gBufferPostTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags);

    gBufferBrightPassTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags);
    gBufferDownSamplePassTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::RGBA16F, textureFlagsWithoutMinPoint);
    gBufferUpSamplePassTextures[0] = bgfx::createTexture2D(width, height, false, 1, bgfx::TextureFormat::RGBA16F, textureFlags);
    gBufferBlurBlumPassTextures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::RGBA16F, textureFlagsWithoutMinPoint);
    gBufferBlurBlumPass1Textures[0] = bgfx::createTexture2D(halfWidth, halfHeight, false, 1, bgfx::TextureFormat::RGBA16F, textureFlagsWithoutMinPoint);

    static bool once = false;
    if (!once) {
        once = true;
        gBufferShadowMapTextures[0] = bgfx::createTexture2D(2048, 2048, false, 1, bgfx::TextureFormat::D24S8, depthTextureFlags); 
        gBufferShadowMap = bgfx::createFrameBuffer(1, gBufferShadowMapTextures, false);



        std::vector<uint8_t> fallbackbuff{
            255, 0, 0, 255
        };
        NoTextureFallback = bgfx::createTexture2D(
            1, 1, false, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_NONE,
            bgfx::copy(fallbackbuff.data(), static_cast<uint32_t>(fallbackbuff.size()))
        );
    }

    gBuffer = bgfx::createFrameBuffer(4, gBufferTextures, false);
    gBufferLight = bgfx::createFrameBuffer(1, gBufferLightTextures, false);
    gBufferTransparency = bgfx::createFrameBuffer(2, gBufferTransparencyTextures, false);
    gBufferAO = bgfx::createFrameBuffer(1, gBufferAOTextures, false);
    gBufferAOBL = bgfx::createFrameBuffer(1, gBufferAOBLTextures, false);
    gBufferAOBL1 = bgfx::createFrameBuffer(1, gBufferAOBL1Textures, false);
    gBufferPost = bgfx::createFrameBuffer(1, gBufferPostTextures, false);
    gBufferBrightPass = bgfx::createFrameBuffer(1, gBufferBrightPassTextures, false);
    gBufferDownSamplePass = bgfx::createFrameBuffer(1, gBufferDownSamplePassTextures, false);
    gBufferUpSamplePass = bgfx::createFrameBuffer(1, gBufferUpSamplePassTextures, false);
    gBufferBlurBlumPass = bgfx::createFrameBuffer(1, gBufferBlurBlumPassTextures, false);
    gBufferBlurBlumPass1 = bgfx::createFrameBuffer(1, gBufferBlurBlumPass1Textures, false);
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

    u_shadowMatrix = bgfx::createUniform("u_shadowMatrix", bgfx::UniformType::Mat4);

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

    s_MipmapX2 = bgfx::createUniform("s_MipmapX2",  bgfx::UniformType::Sampler);
    s_MipmapX4 = bgfx::createUniform("s_MipmapX4",  bgfx::UniformType::Sampler);
    s_MipmapX8 = bgfx::createUniform("s_MipmapX8",  bgfx::UniformType::Sampler);
    s_MipmapX16 = bgfx::createUniform("s_MipmapX16",  bgfx::UniformType::Sampler);
}