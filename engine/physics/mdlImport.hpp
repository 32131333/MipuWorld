#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include "../assetmanager/AssetManager.hpp"
#include "../assetmanager/Handler.hpp"
#include "../assetmanager/AssetType.hpp"
#include "../assetmanager/AssetTypes/Model.hpp"

#include "jsome.hpp"

namespace mpJtWorldMdlImport {
    std::unordered_map<std::string, JPH::RefConst<JPH::Shape>> CollisionShapes;
    std::unordered_map<std::string, JPH::RefConst<JPH::Shape>> MeshCollisionShapes;

    struct Data {
        std::string AssetName;

        ~Data() {
            auto it0 = CollisionShapes.find(AssetName);
            if (it0 != CollisionShapes.end()) {
                CollisionShapes.erase(it0);
            }

            auto it1 = MeshCollisionShapes.find(AssetName);
            if (it1 != MeshCollisionShapes.end()) {
                MeshCollisionShapes.erase(it1);
            }
        }
    };


    void onAssetImported(Data* data);
    void onAssetDestroying(Data* data);

    void Remove(void* rwptr) {
        auto ptr = static_cast<Data*>(rwptr);
        onAssetDestroying(ptr);
        //std::cout << "[System] Freeing the obj in addr " << ptr << std::endl;
        delete ptr;
    }


    bool Handle(MipuWorldAssetManager::Asset* asset) {
        Data* data = new Data{asset->AssetName};
        auto* mdl = asset->Imported[0].get<MipuWorldAssetManager::AssetTypes::Model::State>();

        try {
            CollisionShapes[asset->AssetName] = createCollisionConvexHullShapeFromGltfBuffer(mdl->model);
            MeshCollisionShapes[asset->AssetName] = createCollisionMeshShapeFromGltfBuffer(mdl->model);
            //mdl->Model;

            //std::cout << "[System] Writing the obj in addr " << data << std::endl;
            asset->Imported[3].write(data);
            asset->Imported[3].writeRemover(Remove); // Записывается адрес функции

            onAssetImported(data);
        } catch(...) {
            delete data;
            asset->Imported[3].write(nullptr);
            asset->Imported[3].writeRemover(nullptr);
            return false;
        }
        return true;
    }

    void Init() {
        static bool once = true;
        if (once) {
            once = false;

            MipuWorldAssetManager::Handler::registerHandler(
                MipuWorldAssetManager::AssetType::Model,
                Handle
            );
        }
    }
};