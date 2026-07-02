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

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>

#include "../tinygltf.hpp"


// Импорт GLB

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

static void processNodeForConvexHull(
    const tinygltf::Model& model,
    int nodeIdx,
    const glm::mat4& parentTransform,
    JPH::Array<JPH::Vec3>& points) 
{
    if (nodeIdx < 0 || nodeIdx >= static_cast<int>(model.nodes.size())) return;

    const auto& node = model.nodes[nodeIdx];
    glm::mat4 globalTransform = parentTransform * getLocalTransform(node);

    if (node.mesh >= 0 && node.mesh < static_cast<int>(model.meshes.size())) {
        const auto& mesh = model.meshes[node.mesh];

        for (const auto& primitive : mesh.primitives) {
            auto posIt = primitive.attributes.find("POSITION");
            if (posIt == primitive.attributes.end()) continue;

            // Извлекаем позиции через проверенную вспомогательную функцию
            std::vector<float> positions = getAccessorFloats(model, posIt->second);
            size_t vertexCount = positions.size() / 3;

            for (size_t i = 0; i < vertexCount; ++i) {
                glm::vec4 localPos(positions[3 * i + 0], positions[3 * i + 1], positions[3 * i + 2], 1.0f);
                glm::vec4 worldPos = globalTransform * localPos;

                points.push_back(JPH::Vec3(worldPos.x, worldPos.y, worldPos.z));
            }
        }
    }

    for (int childIdx : node.children) {
        processNodeForConvexHull(model, childIdx, globalTransform, points);
    }
}

JPH::RefConst<JPH::Shape> createCollisionConvexHullShapeFromGltfBuffer(tinygltf::Model& model) {
    JPH::Array<JPH::Vec3> points;
    
    int sceneIdx = model.defaultScene >= 0 ? model.defaultScene : 0;
    if (sceneIdx < static_cast<int>(model.scenes.size())) {
        const auto& scene = model.scenes[sceneIdx];
        for (int rootNodeIdx : scene.nodes) {
            processNodeForConvexHull(model, rootNodeIdx, glm::mat4(1.0f), points);
        }
    }

    if (points.empty()) return nullptr;

    JPH::ConvexHullShapeSettings settings(points);
    JPH::Shape::ShapeResult result = settings.Create();
    if (!result.IsValid()) return nullptr;

    return result.Get();
}


static void processNodeForMeshShape(
    const tinygltf::Model& model,
    int nodeIdx,
    const glm::mat4& parentTransform,
    JPH::VertexList& joltVertices,
    JPH::IndexedTriangleList& joltTriangles,
    uint32_t& vertexOffset) 
{
    if (nodeIdx < 0 || nodeIdx >= static_cast<int>(model.nodes.size())) return;

    const auto& node = model.nodes[nodeIdx];
    glm::mat4 globalTransform = parentTransform * getLocalTransform(node);

    if (node.mesh >= 0 && node.mesh < static_cast<int>(model.meshes.size())) {
        const auto& mesh = model.meshes[node.mesh];

        for (const auto& primitive : mesh.primitives) {
            auto posIt = primitive.attributes.find("POSITION");
            if (posIt == primitive.attributes.end()) continue;

            std::vector<float> positions = getAccessorFloats(model, posIt->second);
            size_t vertexCount = positions.size() / 3;
            if (vertexCount == 0) continue;

            // Добавляем трансформированные вершины в глобальный список
            for (size_t i = 0; i < vertexCount; ++i) {
                glm::vec4 localPos(positions[3 * i + 0], positions[3 * i + 1], positions[3 * i + 2], 1.0f);
                glm::vec4 worldPos = globalTransform * localPos;

                joltVertices.push_back(JPH::Float3(worldPos.x, worldPos.y, worldPos.z));
            }

            // Извлекаем индексы через getAccessorIndices
            std::vector<uint32_t> indices32 = getAccessorIndices(model, primitive.indices);

            if (!indices32.empty()) {
                for (size_t i = 0; i < indices32.size(); i += 3) {
                    joltTriangles.push_back(JPH::IndexedTriangle(
                        vertexOffset + indices32[i],
                        vertexOffset + indices32[i + 1],
                        vertexOffset + indices32[i + 2]
                    ));
                }
            } else {
                // Если индексов нет, строим последовательно по вершинам
                for (size_t i = 0; i < vertexCount; i += 3) {
                    joltTriangles.push_back(JPH::IndexedTriangle(
                        vertexOffset + static_cast<uint32_t>(i),
                        vertexOffset + static_cast<uint32_t>(i) + 1,
                        vertexOffset + static_cast<uint32_t>(i) + 2
                    ));
                }
            }

            // Смещаем оффсет на количество добавленных вершин в этом примитиве
            vertexOffset += static_cast<uint32_t>(vertexCount);
        }
    }

    for (int childIdx : node.children) {
        processNodeForMeshShape(model, childIdx, globalTransform, joltVertices, joltTriangles, vertexOffset);
    }
}

JPH::RefConst<JPH::Shape> createCollisionMeshShapeFromGltfBuffer(tinygltf::Model& model) {
    JPH::VertexList joltVertices;
    JPH::IndexedTriangleList joltTriangles;
    uint32_t vertexOffset = 0;

    int sceneIdx = model.defaultScene >= 0 ? model.defaultScene : 0;
    if (sceneIdx < static_cast<int>(model.scenes.size())) {
        const auto& scene = model.scenes[sceneIdx];
        for (int rootNodeIdx : scene.nodes) {
            processNodeForMeshShape(model, rootNodeIdx, glm::mat4(1.0f), joltVertices, joltTriangles, vertexOffset);
        }
    }

    if (joltVertices.empty() || joltTriangles.empty()) return nullptr;

    JPH::MeshShapeSettings settings(joltVertices, joltTriangles);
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
