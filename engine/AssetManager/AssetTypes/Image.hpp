#pragma once

//#define STB_IMAGE_IMPLEMENTATION
//#include "stb_image.h"
#include "./../../tinygltf.hpp"

#include "../AssetManager.hpp"


namespace MipuWorldAssetManager {
namespace AssetTypes {
namespace Image {
    struct State {
        int width;
        int height;
        int channels;
        unsigned char* pixels = nullptr;

        ~State() {
            if (pixels) stbi_image_free(pixels);
        }
    };

    void Remove(void* rwptr) {
        delete static_cast<State*>(rwptr);
    };
    bool ConfirmType(Asset* asset) {
        const std::vector<uint8_t>& buffer = asset->rawData;
        
        State* s = new State{};

        int is_image = stbi_info_from_memory(buffer.data(), static_cast<int>(buffer.size()), 
                &s->width, &s->height, &s->channels);

        if (!is_image) {
            delete s;
            return false;
        }

        s->pixels = stbi_load_from_memory(buffer.data(), static_cast<int>(buffer.size()), 
                &s->width, &s->height, &s->channels, STBI_rgb_alpha);
        
        if (s->pixels == nullptr) {
            // Такой случай возможен?
            delete s;
            return false;
        }

        asset->Imported[0].write(s);
        asset->Imported[0].writeRemover(Remove);

        return true;
    };
}
}
}