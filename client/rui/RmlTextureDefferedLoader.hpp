#pragma once

#include "../../engine/assetmanager/AssetManager.hpp"
#include "../../engine/assetmanager/Handler.hpp"
#include "../../engine/assetmanager/AssetType.hpp"
#include "../../engine/assetmanager/AssetTypes/Image.hpp"

#include "RIEntity.hpp"

#include <RmlUi/Core.h>

namespace RmlTextureDefferedLoader {
    bool u=false;
    bool Handle(MipuWorldAssetManager::Asset* asset) {
        RIEntity* e = asset->Imported[2].get<RIEntity>();

        // АДРЕС ПОДТВЕРЖДАЕТ, ЧТО В RML ОБЪЯВЛЯЛАСЬ ЭТОТ КОНТЕНТ

        if (e!=nullptr) {
            bool released = Rml::ReleaseTexture(asset->AssetName);
            //Rml::LoadTexture(asset->AssetName);
            if (released) u=true;
            //std::cout << "[Client] " << (released ? "true" : "false") << std::endl;
        } else {
            //std::cout << "[Client] Addr is nullptr" << std::endl;
        }

        return true;
    }

    void Init() {
        MipuWorldAssetManager::Handler::registerHandler(
            MipuWorldAssetManager::AssetType::Image, Handle
        );
    }
};