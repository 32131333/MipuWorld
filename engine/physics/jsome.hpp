#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h> // ИСПРАВЛЕНО: добавили инклюд смещения

#include <vector>
#include <string>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "tiny_gltf.h"

JPH::RefConst<JPH::Shape> createCollisionConvexHullShapeFromGltfBuffer(const std::vector<std::byte>& data) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;

    if (!loader.LoadBinaryFromMemory(&model, &err, &warn, 
        reinterpret_cast<const unsigned char*>(data.data()), data.size())) {
        return nullptr;
    }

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
