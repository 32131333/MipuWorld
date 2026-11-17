#pragma once

#include <RmlUi/rmlui.h>

#include "AssetFile.hpp"

#include "../../engine/assetmanager/AssetManager.hpp"

class AssetFileInterface : public Rml::FileInterface {
    Rml::File* Open(const Rml::String& path) override {
        auto asset = MipuWorldAssetManager::use(path);
        if (!asset.second->isRawReady.load()) asset.second->getting_thread.join();

        if (asset.second->isSuccesfullyLoaded) {
            return new AssetFile(asset.second, asset.first);
        }

        MipuWorldAssetManager::unuse(asset.first);
        return nullptr;
    }
    void Close(Rml::File* f) override {
        f->Close();
        delete f;
    }
};