#pragma once

#include "some.hpp"
#include "../../engine/assetmanager/AssetManager.hpp"
#include "../../engine/assetmanager/Handler.hpp"
#include "../../engine/assetmanager/AssetType.hpp"
#include "../../engine/assetmanager/AssetTypes/Model.hpp"

namespace ClientMeshImport {
    struct Data {
        ImportedToMipuWorldModel* ptr;

        ~Data() {
            delete ptr;
        }
    };

    void Remove(void* rwptr) {
        delete static_cast<Data*>(rwptr);
    }

    bool Handle(MipuWorldAssetManager::Asset* asset) {
        auto* state = asset->Imported[0].get<MipuWorldAssetManager::AssetTypes::Model::State>();

        Data* data = new Data{};
        data->ptr = ImportGLTF(state->model);

        asset->Imported[4].write(data);
        asset->Imported[4].writeRemover(Remove);

        return true;
    }

    void Init() {
        MipuWorldAssetManager::Handler::registerHandler(
            MipuWorldAssetManager::AssetType::Model, Handle
        );
    }
};