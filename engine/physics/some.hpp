#pragma once

#include <btBulletDynamicsCommon.h>
#include <BulletCollision/GImpact/btGImpactShape.h>
#include <BulletCollision/GImpact/btGImpactCollisionAlgorithm.h>
#include <vector>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "tiny_gltf.h"

btCollisionShape* createCollisionShapeFromGltfBuffer(const std::vector<std::byte>& data) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;

    if (!loader.LoadBinaryFromMemory(&model, &err, &warn, 
        reinterpret_cast<const unsigned char*>(data.data()), data.size())) {
        return nullptr;
    }

    btTriangleMesh* meshInterface = new btTriangleMesh();

    for (const auto& mesh : model.meshes) {
        for (const auto& primitive : mesh.primitives) {
            // 1. Получаем доступ к позициям вершин
            const tinygltf::Accessor& posAccessor = model.accessors[primitive.attributes.at("POSITION")];
            const tinygltf::BufferView& posView = model.bufferViews[posAccessor.bufferView];
            const float* positions = reinterpret_cast<const float*>(&model.buffers[posView.buffer].data[posAccessor.byteOffset + posView.byteOffset]);

            // 2. Получаем доступ к индексам
            const tinygltf::Accessor& indexAccessor = model.accessors[primitive.indices];
            const tinygltf::BufferView& indexView = model.bufferViews[indexAccessor.bufferView];
            
            // Индексы могут быть unsigned short или unsigned int
            if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                const uint16_t* indices = reinterpret_cast<const uint16_t*>(&model.buffers[indexView.buffer].data[indexAccessor.byteOffset + indexView.byteOffset]);
                for (size_t i = 0; i < indexAccessor.count; i += 3) {
                    meshInterface->addTriangle(
                        btVector3(positions[indices[i]*3], positions[indices[i]*3+1], positions[indices[i]*3+2]),
                        btVector3(positions[indices[i+1]*3], positions[indices[i+1]*3+1], positions[indices[i+1]*3+2]),
                        btVector3(positions[indices[i+2]*3], positions[indices[i+2]*3+1], positions[indices[i+2]*3+2])
                    );
                }
            } // ... аналогично для UNSIGNED_INT ...
        }
    }

    // Для стаканчика (чтобы внутрь можно было что-то кинуть) используем:
    //return new btBvhTriangleMeshShape(meshInterface, true);

    btGImpactMeshShape* shape = new btGImpactMeshShape(meshInterface);
    shape->updateBound();

    //delete meshInterface;
    return shape;
}

btCollisionShape* createCollisionConvexHullShapeFromGltfBuffer(const std::vector<std::byte>& data) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;

    if (!loader.LoadBinaryFromMemory(&model, &err, &warn, 
        reinterpret_cast<const unsigned char*>(data.data()), data.size())) {
        return nullptr;
    }

    //btTriangleMesh* meshInterface = new btTriangleMesh();
    btConvexHullShape* shape = new btConvexHullShape();

    for (const auto& mesh : model.meshes) {
        for (const auto& primitive : mesh.primitives) {
            // 1. Получаем доступ к позициям вершин
            const tinygltf::Accessor& posAccessor = model.accessors[primitive.attributes.at("POSITION")];
            const tinygltf::BufferView& posView = model.bufferViews[posAccessor.bufferView];
            const float* positions = reinterpret_cast<const float*>(&model.buffers[posView.buffer].data[posAccessor.byteOffset + posView.byteOffset]);

            // 2. Получаем доступ к индексам
            const tinygltf::Accessor& indexAccessor = model.accessors[primitive.indices];
            const tinygltf::BufferView& indexView = model.bufferViews[indexAccessor.bufferView];

            for (size_t i = 0; i < posAccessor.count; ++i) {
                shape->addPoint(btVector3(positions[i*3], positions[i*3+1], positions[i*3+2]));
            }
        }
    }

    // Для стаканчика (чтобы внутрь можно было что-то кинуть) используем:
    //return new btBvhTriangleMeshShape(meshInterface, true);

    //delete meshInterface;
    shape->optimizeConvexHull();
    return shape;
}

btCollisionShape* mpBtPrimitive(const int& i, const btVector3& size) {
    // ВАЖНО: Bullet BoxShape принимает half-extents (половину размера)
    btVector3 halfSize = size * 0.5f;

    switch (i) {
        case 1: // Sphere
            // Берем среднее или одно из измерений за радиус
            return new btSphereShape(halfSize.x()); 
        case 2: // Cylinder
            // Принимает half-extents. Ось по умолчанию - Y.
            return new btCylinderShape(halfSize);
        case 3: // Capsule
            // Радиус и высота (высота между центрами полусфер)
            return new btCapsuleShape(halfSize.x(), halfSize.y() * 2.0f);
        case 4: // Cone
            // Радиус и полная высота
            return new btConeShape(halfSize.x(), size.y());
        default: // Box
            return new btBoxShape(halfSize); 
    }
}