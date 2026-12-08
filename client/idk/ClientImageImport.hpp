#pragma once

#include "../../engine/assetmanager/AssetManager.hpp"
#include "../../engine/assetmanager/Handler.hpp"
#include "../../engine/assetmanager/AssetType.hpp"
#include "../../engine/assetmanager/AssetTypes/Image.hpp"

#include "GenerateMipMaps.hpp"

namespace ClientImageImport {
    struct Data {
        bgfx::TextureHandle texture = BGFX_INVALID_HANDLE;

        TextureMipmaps mipmaps; // Впринципе, она самоуничтожится

        ~Data() {
            if (bgfx::isValid(texture)) bgfx::destroy(texture);
        }
    };

    void Remove(void* rwptr) {
        delete static_cast<Data*>(rwptr);
    }

    bool Handle(MipuWorldAssetManager::Asset* asset) {
        auto* state = asset->Imported[0].get<MipuWorldAssetManager::AssetTypes::Image::State>();

        Data* data = new Data{};

        bgfx::TextureFormat::Enum fmt = bgfx::TextureFormat::RGBA8;
        
        uint64_t flags = BGFX_SAMPLER_NONE;

        data->texture = bgfx::createTexture2D(
            static_cast<uint16_t>(state->width),
            static_cast<uint16_t>(state->height),
            false, 1, fmt, flags,
            bgfx::copy(state->pixels, state->width*state->height*state->channels)
        );

        TextureMipmaps::deferOrGenerate({
            &data->mipmaps,
            data->texture,
            static_cast<uint16_t>(state->width),
            static_cast<uint16_t>(state->height),
        });

        asset->Imported[1].write(data);
        asset->Imported[1].writeRemover(Remove);

        return true;
    }

    void Init() {
        MipuWorldAssetManager::Handler::registerHandler(
            MipuWorldAssetManager::AssetType::Image, Handle
        );
    }
};