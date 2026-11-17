#pragma once

#include <RmlUi/Core.h>
#include "../../engine/assetmanager/AssetManager.hpp"

class AssetFileInterface : public Rml::FileInterface {
private:
    
    struct AssetFile {
        MipuWorldAssetManager::Asset* asset = nullptr;
        size_t pos_ = 0;
    };
public:
    Rml::FileHandle Open(const Rml::String& path) override {
        auto asset = MipuWorldAssetManager::use(path);
        if (!asset.second->isRawReady.load()) asset.second->getting_thread.join();


        if (asset.second->isSuccesfullyLoaded) {
            AssetFile* a = new AssetFile{asset.second};
            return (Rml::FileHandle)a;
        }

        return 0;
    }
    void Close(Rml::FileHandle file) override {
        if (file==0) return;
        auto* a = (AssetFile*)file;
        MipuWorldAssetManager::unuse(a->asset);
        delete a;
    };

    size_t Read(void* buf, size_t size, Rml::FileHandle file) override {
        if (file==0) return 0;
        auto* a = (AssetFile*)file;

        auto& asset_ = a->asset;
        auto& pos_ = a->pos_;

        const auto& d = asset_->rawData;
        size_t n = std::min(size, d.size() - pos_);
        std::memcpy(buf, d.data() + pos_, n);
        pos_ += n;
        return n;
    }

    bool Seek(Rml::FileHandle file, long off, int origin) override {
        if (file==0) return false;
        auto* a = (AssetFile*)file;

        auto& asset_ = a->asset;
        auto& pos_ = a->pos_;


        long base = origin == SEEK_SET ? 0
                  : origin == SEEK_CUR ? (long)pos_
                  : (long)asset_->rawData.size();
        long np = base + off;
        if (np < 0 || (size_t)np > asset_->rawData.size()) return false;
        pos_ = (size_t)np;
        return true;
    }

    size_t Tell(Rml::FileHandle file) override { 
        if (file==0) return 0;
        auto* a = (AssetFile*)file;
        return a->pos_;
    }
};