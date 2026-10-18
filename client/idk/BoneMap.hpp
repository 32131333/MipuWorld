#pragma once

#include <unordered_map>
#include <cstdint>

#include "some.hpp"

namespace BoneMap {
    const uint32_t textureWidth = 4; 
    //const uint32_t textureHeight = maxBonesPerModel * maxInstances;

    struct BoneMapEntity {
        bgfx::TextureHandle texture = BGFX_INVALID_HANDLE;
        uint32_t height;
        uint32_t width;
        uint32_t bonesPerInstance;
        uint32_t instancesCount = 0;
        uint8_t unusedTicksLeft = 255;
    };
    std::unordered_map<ImportedToMipuWorldModel*, BoneMapEntity> BoneMeshMap;

    bgfx::TextureHandle createBoneMap(uint32_t bonesPerInstance, uint32_t count) {
        return bgfx::createTexture2D(
            textureWidth,
            bonesPerInstance * count,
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

    BoneMapEntity& getMap(Mesh* m, uint32_t bonesPerInstance, uint32_t countedInstances) {
        auto it = BoneMeshMap.find(m);
        if (it != BoneMeshMap.end()) {
            auto& data = it->second;
            data.unusedTicksLeft = 255;

            // Проверка. Если countedInstances стало меньше требуемого
            if (data.instancesCount < countedInstances) {
                bgfx::destroy(data.texture);

                uint32_t rounded = roundCount(countedInstances);
                data.instancesCount = rounded;
                data.bonesPerInstance = bonesPerInstance;
                data.texture = createBoneMap(bonesPerInstance, rounded);
                
                data.height = bonesPerInstance * rounded;
                data.width = textureWidth;
            }
            // А если больше?
            // Впринципе вопрос сложности реаллоцирования памяти
            // Думаю, это хорошо снизит производительность

            return data;
        } else {
            BoneMapEntity newdata;

            uint32_t rounded = roundCount(countedInstances);
            newdata.texture = createBoneMap(bonesPerInstance, rounded);
            newdata.instancesCount = rounded;
            newdata.bonesPerInstance = bonesPerInstance;

            newdata.height = bonesPerInstance * rounded;
            newdata.width = textureWidth;

            //BoneMeshMap[m] = std::move(newdata);
            //return newdata;
            auto inserted = BoneMeshMap.insert({m, std::move(newdata)});
            return inserted.first->second;
        }
    }

    void tickUnused() {
        // Сама текстура хотя и удаляется отложенно, но
        // этот тик важен для того, если неожиданно меш снова появится на сцене
        auto it = BoneMeshMap.begin();
        while (it != BoneMeshMap.end()) {
            auto& data = it->second;
            data.unusedTicksLeft--;
            if (data.unusedTicksLeft == 0) {
                bgfx::destroy(data.texture);
                it = BoneMeshMap.erase(it);
            } else {
                it++;
            }
        }
    }
};