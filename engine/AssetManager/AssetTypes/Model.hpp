#pragma once

#include "./../../tinygltf.hpp"

#include "../AssetManager.hpp"

namespace MipuWorldAssetManager {
namespace AssetTypes {
namespace Model {
    struct State {
        tinygltf::Model model;
        tinygltf::TinyGLTF loader;
        std::string err, warn;
    };
    
    void Remove(void* rwptr) {
        delete static_cast<State*>(rwptr);
    }

    bool ConfirmType(Asset* asset) {
        const auto& data = asset->rawData; // std::vector<uint8_t>
        // 1. Этап панимания таво шо да
        // А как это?
        // Может через первичные данные в rawData?
        if (data.size() < 12) return false;
        if (!(data[0] == 'g' && data[1] == 'l' && data[2] == 'T' && data[3] == 'F') && !(data[0] == '{')) {
            // gltf
            // Если не бинарни
            // И не подтвердён JSON
            return false;
        }


        State* state = new State{};

        // 2. Этап чтения
        bool success = false;
        if (data[0] != '{') {
            success = state->loader.LoadBinaryFromMemory(&state->model, &state->err, &state->warn, 
                    reinterpret_cast<const unsigned char*>(data.data()), data.size());
        } else {
            success = state->loader.LoadASCIIFromString(
                &state->model, &state->err, &state->warn, 
                reinterpret_cast<const char*>(data.data()), data.size(), /*baseDir*/ ""
            );
        }


        if (!success) {
            std::cerr << "[System] Cannot read asset as Model: " << state->err << std::endl;
            delete state; // Тип не подтверждён. Да и незачем state
            return false;
        }

        asset->Imported[0].write(state);
        asset->Imported[0].writeRemover(Remove);

        return true;
    }
};
};
};