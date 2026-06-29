#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>

#include <vector>
#include <string>
#include <optional>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "tiny_gltf.h"

std::optional<tinygltf::Model> _loadGLBFromBytes(const std::vector<std::byte>& data) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;

    if (!loader.LoadBinaryFromMemory(&model, &err, &warn, 
        reinterpret_cast<const unsigned char*>(data.data()), data.size())) {
        return std::nullopt;
    }
    return model;
}

JPH::RefConst<JPH::Shape> createCollisionConvexHullShapeFromGltfBuffer(tinygltf::Model& model) {
    JPH::Array<JPH::Vec3> points;
    
    for (const auto& mesh : model.meshes) {
        for (const auto& primitive : mesh.primitives) {
            const tinygltf::Accessor& posAccessor = model.accessors[primitive.attributes.at("POSITION")];
            const tinygltf::BufferView& posView = model.bufferViews[posAccessor.bufferView];
            const float* positions = reinterpret_cast<const float*>(&model.buffers[posView.buffer].data[posAccessor.byteOffset + posView.byteOffset]);

            for (size_t i = 0; i < posAccessor.count; ++i) {
                JPH::Vec3 p(positions[i*3], positions[i*3+1], positions[i*3+2]);
                points.push_back(p);
            }
        }
    }

    JPH::ConvexHullShapeSettings settings(points);
    JPH::Shape::ShapeResult result = settings.Create();
    if (!result.IsValid()) return nullptr;

    JPH::RefConst<JPH::Shape> base_shape = result.Get();

    return base_shape;
}

JPH::RefConst<JPH::Shape> createCollisionMeshShapeFromGltfBuffer(tinygltf::Model& model) {
    JPH::VertexList joltVertices;
    JPH::IndexedTriangleList joltTriangles;

    uint32_t vertexOffset = 0; 

    for (const auto& mesh : model.meshes) {
        for (const auto& primitive : mesh.primitives) {
            if (primitive.attributes.find("POSITION") == primitive.attributes.end()) continue;
            
            const tinygltf::Accessor& posAccessor = model.accessors[primitive.attributes.at("POSITION")];
            const tinygltf::BufferView& posView = model.bufferViews[posAccessor.bufferView];
            const float* positions = reinterpret_cast<const float*>(
                &model.buffers[posView.buffer].data[posAccessor.byteOffset + posView.byteOffset]
            );

            for (size_t i = 0; i < posAccessor.count; ++i) {
                joltVertices.push_back(JPH::Float3(positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2]));
            }

            if (primitive.indices >= 0) {
                const tinygltf::Accessor& indexAccessor = model.accessors[primitive.indices];
                const tinygltf::BufferView& indexView = model.bufferViews[indexAccessor.bufferView];
                const auto& buffer = model.buffers[indexView.buffer];
                const unsigned char* indexData = &buffer.data[indexAccessor.byteOffset + indexView.byteOffset];

                for (size_t i = 0; i < indexAccessor.count; i += 3) {
                    uint32_t idx0 = 0, idx1 = 0, idx2 = 0;

                    if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
                        const uint32_t* buf = reinterpret_cast<const uint32_t*>(indexData);
                        idx0 = buf[i]; idx1 = buf[i + 1]; idx2 = buf[i + 2];
                    } else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                        const uint16_t* buf = reinterpret_cast<const uint16_t*>(indexData);
                        idx0 = buf[i]; idx1 = buf[i + 1]; idx2 = buf[i + 2];
                    } else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE) {
                        const uint8_t* buf = reinterpret_cast<const uint8_t*>(indexData);
                        idx0 = buf[i]; idx1 = buf[i + 1]; idx2 = buf[i + 2];
                    }

                    joltTriangles.push_back(JPH::IndexedTriangle(
                        vertexOffset + idx0, 
                        vertexOffset + idx1, 
                        vertexOffset + idx2
                    ));
                }
            } else {
                for (size_t i = 0; i < posAccessor.count; i += 3) {
                    joltTriangles.push_back(JPH::IndexedTriangle(
                        vertexOffset + (uint32_t)i, 
                        vertexOffset + (uint32_t)i + 1, 
                        vertexOffset + (uint32_t)i + 2
                    ));
                }
            }

            vertexOffset += static_cast<uint32_t>(posAccessor.count);
        }
    }

    // Создаем настройки MeshShape
    JPH::MeshShapeSettings settings(joltVertices, joltTriangles);
    
    // Опционально: можно указать ID материалов для разных типов поверхностей (трава, песок, асфальт)
    // settings.mTriangleMaterials.resize(joltTriangles.size(), ...);

    JPH::Shape::ShapeResult result = settings.Create();
    if (!result.IsValid()) return nullptr;

    return result.Get();
}

JPH::RefConst<JPH::Shape> mpJtPrimitive(const int i, const JPH::Vec3& size) {
    JPH::Vec3 halfSize = size * 0.5f;

    switch (i) {
        case 1: // Sphere
            return new JPH::SphereShape(halfSize.GetX()); 
        case 2: // Cylinder
            return new JPH::CylinderShape(halfSize.GetY(), halfSize.GetX());
        case 3: // Capsule
            return new JPH::CapsuleShape(halfSize.GetY(), halfSize.GetX());
        case 4: // Cone
            // ИСПРАВЛЕНО: В Jolt нет отдельного класса ConeShape. 
            // Конусы создаются как частный случай цилиндра с помощью вызова настроек!
            return new JPH::CylinderShape(halfSize.GetY(), halfSize.GetX(), 0.0f); // Третий параметр 0.0f делает верхний радиус нулевым (конусом)
        default: // Box
            return new JPH::BoxShape(halfSize); 
    }
}
