#pragma once

#include "some.hpp"
#include "../../engine/assetmanager/AssetManager.hpp"
#include "../../engine/assetmanager/Handler.hpp"
#include "../../engine/assetmanager/AssetType.hpp"
#include "../../engine/assetmanager/AssetTypes/Model.hpp"

namespace ClientMeshImport {
    struct MpWrldMdlImportedData {
        ImportedToMipuWorldModel* ptr;

        ~MpWrldMdlImportedData() {
            delete ptr;
        }
    };

    void Remove(void* rwptr) {
        delete static_cast<MpWrldMdlImportedData*>(rwptr);
    }

    bool Handle(MipuWorldAssetManager::Asset* asset) {
        auto* state = asset->Imported[0].get<MipuWorldAssetManager::AssetTypes::Model::State*>();

        MpWrldMdlImportedData* data = new MpWrldMdlImportedData{};
        data->ptr = ImportGLTF(state->model);

        asset->Imported[4].write(data);
        asset->Imported[4].writeRemover(Remove);

        return true;
    }

    void Init() {
        MipuWorldAssetManaget::Handler::registerHandler(
            AssetType::Model, Handle
        );
    }
};