#pragma once

class AssetFile : public Rml::File {
    MipuWorldAssetManager::Asset* asset_;
    size_t pos = 0;
    size_t assetIndex = 0;
public:
    AssetFile(MipuWorldAssetManager::Asset* asset, size_t a) : asset_(asset) : assetIndex(a) {}

    size_t Read(void* buf, size_t size) override {
        const auto& d = asset_->rawData;              // без копии
        size_t n = std::min(size, d.size() - pos_);
        std::memcpy(buf, d.data() + pos_, n);
        pos_ += n;
        return n;
    }
    bool Seek(long off, int origin) override {
        long base = origin == SEEK_SET ? 0
                  : origin == SEEK_CUR ? (long)pos_
                  : (long)asset_->rawData.size();
        long np = base + off;
        if (np < 0 || (size_t)np > asset_->rawData.size()) return false;
        pos_ = (size_t)np;
        return true;
    }

    size_t Tell() override { return pos_; }
    bool Close() override { 
        MipuWorldAssetManager::unuse(assetIndex);
        return true;
    }
    int assetIndex() const { return assetIndex_; }
};