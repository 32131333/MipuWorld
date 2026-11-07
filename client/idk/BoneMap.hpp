#pragma once

#include <unordered_map>
#include <cstdint>

namespace BoneMap {
    const uint32_t textureWidth = 4; 
    //const uint32_t textureHeight = maxBonesPerModel * maxInstances;
    
    bgfx::TextureHandle createBoneMap(uint32_t bonesPerInstance, uint32_t count, uint32_t mPixRounded) {
        return bgfx::createTexture2D(
            textureWidth, // 4 пикселя - rgba для матриц
            (bonesPerInstance+mPixRounded) * count,
            false,
            1,
            bgfx::TextureFormat::RGBA32F,
            BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT | BGFX_SAMPLER_MIP_POINT
        );
    }

    uint32_t roundCount(uint32_t self) {
        // Формула выравнивания вверх до ближайшего кратного 8
        return (self + 7) & ~7;
    }

    uint32_t pixRound(uint32_t self) {
        return (self+15)/16;
    }



    struct BoneMapEntity {
        bgfx::TextureHandle texture = BGFX_INVALID_HANDLE;
        uint32_t height;
        uint32_t width;
        uint32_t bonesPerInstance;
        uint32_t instancesCount = 0;
        //uint8_t unusedTicksLeft = 255;
        uint32_t mPixRounded = 0;


    // Default-конструктор
    BoneMapEntity() = default;

    // Конструктор перемещения (Move Constructor) — защищает от мин в std::vector
    BoneMapEntity(BoneMapEntity&& other) noexcept 
        : texture(other.texture)
        , height(other.height)
        , width(other.width)
        , bonesPerInstance(other.bonesPerInstance)
        , instancesCount(other.instancesCount)
        , mPixRounded(other.mPixRounded) 
    {
        // Опустошаем старый объект, чтобы его деструктор не вызвал bgfx::destroy
        other.texture = BGFX_INVALID_HANDLE;
        other.instancesCount = 0;
    }

    // Оператор присваивания перемещением (Move Assignment)
    BoneMapEntity& operator=(BoneMapEntity&& other) noexcept {
        if (this != &other) {
            if (bgfx::isValid(texture)) {
                bgfx::destroy(texture);
            }
            texture = other.texture;
            height = other.height;
            width = other.width;
            bonesPerInstance = other.bonesPerInstance;
            instancesCount = other.instancesCount;
            mPixRounded = other.mPixRounded;

            other.texture = BGFX_INVALID_HANDLE;
            other.instancesCount = 0;
        }
        return *this;
    }

    // Запрещаем копирование, так как текстура уникальна (Rule of 5)
    BoneMapEntity(const BoneMapEntity&) = delete;
    BoneMapEntity& operator=(const BoneMapEntity&) = delete;
    
    
        void initIfNeeded(uint32_t _bonesPerInstance, uint32_t countedInstances, uint32_t morphsCount) {
            uint32_t rounded = roundCount(countedInstances);
            uint32_t targetMPixRounded = pixRound(morphsCount);
            if (bgfx::isValid(texture)) {
                // Ре-инициализация
                if (instancesCount < rounded || bonesPerInstance != _bonesPerInstance || mPixRounded != targetMPixRounded) {
                    bgfx::destroy(texture);

                    instancesCount = rounded;
                    bonesPerInstance = _bonesPerInstance;
                    mPixRounded = targetMPixRounded;
                    texture = createBoneMap(_bonesPerInstance, rounded, targetMPixRounded);
                
                    height = (bonesPerInstance + mPixRounded) * rounded;
                    width = textureWidth;
                }
            } else {
                // Инициализация
                texture = createBoneMap(_bonesPerInstance, rounded, targetMPixRounded);
                instancesCount = rounded;
                bonesPerInstance = _bonesPerInstance;
                mPixRounded = targetMPixRounded;

                height = (bonesPerInstance + mPixRounded) * rounded;
                width = textureWidth;
            }
        }

        ~BoneMapEntity() {
            /*
            
            ВАЖНО!! Ныне BoneMap привязан к самому Mesh
            Но Mesh находится внутри std::vector

            Но вектор не меняется после инициализации модели
            ВАЖНО!!!!!!!!! Этоа бомба отложенного времени станет опасным, если векттор будет динамически меняться
            Но во время рендепингаа перемещение почти что не происходит
            
            */

            if (bgfx::isValid(texture)) bgfx::destroy(texture);
            texture = BGFX_INVALID_HANDLE; // На всякий случай
        }
    };
};