#pragma once


// Я не могу включить его по несколько раз
// Поэтому я включаю его через `#pragma once` файл
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "tiny_gltf.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>

// Та же функция, что и с клиента для рендера
static glm::mat4 getLocalTransform(const tinygltf::Node& node) {
    // Если в ноде сразу зашита матрица
    if (node.matrix.size() == 16) {
        return glm::make_mat4(node.matrix.data());
    }

    // Иначе собираем из TRS (Translation, Rotation, Scale)
    glm::mat4 transform = glm::mat4(1.0f);

    if (node.translation.size() == 3) {
        transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
    }

    if (node.rotation.size() == 4) {
        // В glTF кватернион записан как [x, y, z, w]
        glm::quat q = glm::quat(
            static_cast<float>(node.rotation[3]), // w
            static_cast<float>(node.rotation[0]), // x
            static_cast<float>(node.rotation[1]), // y
            static_cast<float>(node.rotation[2])  // z
        );
        transform = transform * glm::toMat4(q);
    }

    if (node.scale.size() == 3) {
        transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
    }

    return transform;
}

// Вспомогательные фнукции, написанные DeepSeek. Я просто надеюсь, что он за раз напишет импорт
// Вспомогательная функция: конвертирует данные аксессора в вектор float
static std::vector<float> getAccessorFloats(const tinygltf::Model& model, int accessorIdx) {
    if (accessorIdx < 0) return {};
    const auto& acc = model.accessors[accessorIdx];
    const auto& bufView = model.bufferViews[acc.bufferView];
    const auto& buf = model.buffers[bufView.buffer];

    size_t count = acc.count;
    size_t compSize = tinygltf::GetComponentSizeInBytes(acc.componentType);
    size_t numComponents = tinygltf::GetNumComponentsInType(acc.type);
    size_t stride = acc.ByteStride(bufView);
    if (stride == 0) stride = compSize * numComponents;

    std::vector<float> result(count * numComponents, 0.0f);
    const uint8_t* src = buf.data.data() + bufView.byteOffset + acc.byteOffset;

    for (size_t i = 0; i < count; ++i) {
        const uint8_t* element = src + i * stride;
        for (size_t c = 0; c < numComponents; ++c) {
            size_t idx = i * numComponents + c;
            const uint8_t* compPtr = element + c * compSize;
            // Поддерживаемые типы: float, unsigned byte/short/int (normalized or not)
            switch (acc.componentType) {
                case TINYGLTF_COMPONENT_TYPE_FLOAT:
                    result[idx] = *reinterpret_cast<const float*>(compPtr);
                    break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                    if (acc.normalized)
                        result[idx] = (*reinterpret_cast<const uint8_t*>(compPtr)) / 255.0f;
                    else
                        result[idx] = static_cast<float>(*reinterpret_cast<const uint8_t*>(compPtr));
                    break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                    if (acc.normalized)
                        result[idx] = (*reinterpret_cast<const uint16_t*>(compPtr)) / 65535.0f;
                    else
                        result[idx] = static_cast<float>(*reinterpret_cast<const uint16_t*>(compPtr));
                    break;
                case TINYGLTF_COMPONENT_TYPE_SHORT:
                    result[idx] = static_cast<float>(*reinterpret_cast<const int16_t*>(compPtr));
                    if (acc.normalized) result[idx] /= 32767.0f;
                    break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                    result[idx] = static_cast<float>(*reinterpret_cast<const uint32_t*>(compPtr));
                    break;
                default:
                    break; // другие типы пока не обрабатываем
            }
        }
    }
    return result;
}

// Вспомогательная функция: конвертирует аксессор индексов в вектор uint32_t
static std::vector<uint32_t> getAccessorIndices(const tinygltf::Model& model, int accessorIdx) {
    std::vector<uint32_t> indices;
    if (accessorIdx < 0) return indices;

    const auto& acc = model.accessors[accessorIdx];
    const auto& bufView = model.bufferViews[acc.bufferView];
    const auto& buf = model.buffers[bufView.buffer];

    size_t count = acc.count;
    size_t compSize = tinygltf::GetComponentSizeInBytes(acc.componentType);
    size_t stride = acc.ByteStride(bufView);
    if (stride == 0) stride = compSize;

    const uint8_t* src = buf.data.data() + bufView.byteOffset + acc.byteOffset;
    indices.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        const uint8_t* ptr = src + i * stride;
        uint32_t idx = 0;
        switch (compSize) {
            case 1: idx = *ptr; break;
            case 2: idx = *reinterpret_cast<const uint16_t*>(ptr); break;
            case 4: idx = *reinterpret_cast<const uint32_t*>(ptr); break;
            default: continue;
        }
        indices.push_back(idx);
    }
    return indices;
}