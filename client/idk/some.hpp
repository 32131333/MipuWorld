#pragma once

#include <bgfx/bgfx.h>
#include <vector>
#include <cmath>
#include <cstdint>


struct PosColorVertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v; 
    
    static void init() {
        ms_layout
            .begin()
            .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::Normal,    3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
            .end();
    }
    
    static bgfx::VertexLayout ms_layout;
};
bgfx::VertexLayout PosColorVertex::ms_layout;

struct PosTexCoordVertex {
    float x, y, z;
    float u, v;

    static void init() {
        ms_layout
            .begin()
            .add(bgfx::Attrib::Position,  3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
            .end();
    }
    static bgfx::VertexLayout ms_layout;
};
bgfx::VertexLayout PosTexCoordVertex::ms_layout;

struct Mesh {
    bgfx::VertexBufferHandle vert = BGFX_INVALID_HANDLE;
    bgfx::IndexBufferHandle indx = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle texture = BGFX_INVALID_HANDLE;

    template <size_t N, size_t M>
    static Mesh create(const PosColorVertex (&vertices)[N], const uint16_t (&indices)[M]) {
        Mesh m;
        // N — это автоматически вычисленное количество вершин
        // M — это автоматически вычисленное количество индексов
        m.vert = bgfx::createVertexBuffer(bgfx::copy(vertices, sizeof(PosColorVertex) * N), PosColorVertex::ms_layout);
        m.indx = bgfx::createIndexBuffer(bgfx::copy(indices, sizeof(uint16_t) * M));
        return m;
    }
    static Mesh create(const std::vector<PosColorVertex>& vertices, const std::vector<uint16_t>& indices) {
        Mesh m;
        m.vert = bgfx::createVertexBuffer(bgfx::copy(vertices.data(), sizeof(PosColorVertex) * vertices.size()), PosColorVertex::ms_layout);
        m.indx = bgfx::createIndexBuffer(bgfx::copy(indices.data(), sizeof(uint16_t) * indices.size()));
        return m;
    }
    static Mesh create(const std::vector<PosColorVertex>& vertices,
                       const std::vector<uint32_t>& indices) {
        Mesh m;
        m.vert = bgfx::createVertexBuffer(
            bgfx::copy(vertices.data(), sizeof(PosColorVertex) * vertices.size()),
            PosColorVertex::ms_layout);
        m.indx = bgfx::createIndexBuffer(
            bgfx::copy(indices.data(), sizeof(uint32_t) * indices.size()),
            BGFX_BUFFER_INDEX32);
        return m;
    }

    void draw(bgfx::UniformHandle s_texture, bgfx::UniformHandle u_meshData) const {
        bgfx::setVertexBuffer(0, vert);
        bgfx::setIndexBuffer(indx);

        float meshData[4] = {
            bgfx::isValid(texture) ? 1.0f : 0.0f,
            0.0f, 0.0f, 0.0f
        };
        bgfx::setUniform(u_meshData, meshData);

        if (bgfx::isValid(texture)) {
            bgfx::setTexture(0, s_texture, texture);
        }
    }
    void set() {
        bgfx::setVertexBuffer(0, vert);
        bgfx::setIndexBuffer(indx);
    }
};


bgfx::VertexBufferHandle s_quadVB = BGFX_INVALID_HANDLE;
bgfx::IndexBufferHandle s_quadIB = BGFX_INVALID_HANDLE;

void initQuad() {
    PosTexCoordVertex::init();

    PosTexCoordVertex vertices[] = {
        { -1.0f,  1.0f, 0.0f,  0.0f, 0.0f },
        {  1.0f,  1.0f, 0.0f,  1.0f, 0.0f },
        { -1.0f, -1.0f, 0.0f,  0.0f, 1.0f },
        {  1.0f, -1.0f, 0.0f,  1.0f, 1.0f },
    };

    uint16_t indices[] = { 0, 1, 2, 1, 3, 2 };

    // ИСПОЛЬЗУЕМ bgfx::copy вместо bgfx::makeRef
    s_quadVB = bgfx::createVertexBuffer(bgfx::copy(vertices, sizeof(vertices)), PosTexCoordVertex::ms_layout);
    s_quadIB = bgfx::createIndexBuffer(bgfx::copy(indices, sizeof(indices)));
}


std::vector<Mesh> initiliazePrimitives() {
    std::vector<Mesh> result;
    const float PI = std::numbers::pi_v<float>;

    /* По старому порядку, работает всё так:

    0. Куб
    1. Сфера
    2. Цилиндр
    3. Капсула
    4. Конус 

    */

    // Куб
    std::vector<PosColorVertex> cubeVerts = {
        // Передняя грань (Нормаль Z+)
        {-1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f}, // 0
        { 1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f}, // 1
        {-1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f}, // 2
        { 1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f}, // 3

        // Задняя грань (Нормаль Z-)
        { 1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f}, // 4
        {-1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f}, // 5
        { 1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f}, // 6
        {-1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f}, // 7

        // Верхняя грань (Нормаль Y+)
        {-1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f}, // 8
        { 1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f}, // 9
        {-1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f}, // 10
        { 1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f}, // 11

        // Нижняя грань (Нормаль Y-)
        {-1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f}, // 12
        { 1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f}, // 13
        {-1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f}, // 14
        { 1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f}, // 15

        // Правая грань (Нормаль X+)
        { 1.0f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f}, // 16
        { 1.0f,  1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f}, // 17
        { 1.0f, -1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f}, // 18
        { 1.0f, -1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f}, // 19

        // Левая грань (Нормаль X-)
        {-1.0f,  1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f}, // 20
        {-1.0f,  1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f}, // 21
        {-1.0f, -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f}, // 22
        {-1.0f, -1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f}  // 23
    };

    std::vector<uint16_t> cubeIndices = {
         0,  1,  3,    0,  3,  2, // Передняя
         4,  5,  7,    4,  7,  6, // Задняя
         8,  9, 11,    8, 11, 10, // Верхняя
        12, 13, 15,   12, 15, 14, // Нижняя
        16, 17, 19,   16, 19, 18, // Правая
        20, 21, 23,   20, 23, 22  // Левая
    };
    result.push_back(Mesh::create(cubeVerts, cubeIndices));
    

    // Другие примитивы

    // ==========================================
    // 1. СФЕРА
    // ==========================================
    std::vector<PosColorVertex> sphereVerts;
    std::vector<uint16_t> sphereIndices;
    const int sphereSegments = 16;
    const int sphereRings = 16;

    for (int r = 0; r <= sphereRings; ++r) {
        float phi = PI * (float)r / (float)sphereRings;
        for (int s = 0; s <= sphereSegments; ++s) {
            float theta = 2.0f * PI * (float)s / (float)sphereSegments;
            
            float x = sinf(phi) * cosf(theta);
            float y = cosf(phi);
            float z = sinf(phi) * sinf(theta);
            
            sphereVerts.push_back({x, y, z, x, y, z, 0.0f, 0.0f});
        }
    }
    for (int r = 0; r < sphereRings; ++r) {
        for (int s = 0; s < sphereSegments; ++s) {
            int a = r * (sphereSegments + 1) + s;
            int b = a + 1;
            int c = (r + 1) * (sphereSegments + 1) + s;
            int d = c + 1;
            sphereIndices.push_back(a); sphereIndices.push_back(c); sphereIndices.push_back(b);
            sphereIndices.push_back(b); sphereIndices.push_back(c); sphereIndices.push_back(d);
        }
    }
    result.push_back(Mesh::create(sphereVerts, sphereIndices));


    // ==========================================
    // 2. ЦИЛИНДР
    // ==========================================
    std::vector<PosColorVertex> cylVerts;
    std::vector<uint16_t> cylIndices;
    const int cylSegments = 20;
    const float cylHeight = 2.0f;
    const float halfH = cylHeight * 0.5f;

    // 2.1 Боковая поверхность (Нормали смотрят вбок)
    for (int i = 0; i <= cylSegments; ++i) {
        float angle = 2.0f * PI * i / cylSegments;
        float x = cosf(angle);
        float z = sinf(angle);
        
        // Нормаль строго горизонтальна
        cylVerts.push_back({x,  halfH, z, x, 0.0f, z, 0.0f, 0.0f}); // Верх боковины
        cylVerts.push_back({x, -halfH, z, x, 0.0f, z, 0.0f, 0.0f}); // Ниж боковины
    }
    for (int i = 0; i < cylSegments; ++i) {
        int start = i * 2;
        cylIndices.push_back(start); cylIndices.push_back(start + 1); cylIndices.push_back(start + 2);
        cylIndices.push_back(start + 1); cylIndices.push_back(start + 3); cylIndices.push_back(start + 2);
    }

    // 2.2 Верхняя плоская крышка (Нормали строго вверх Y+)
    int topCapStartIdx = cylVerts.size();
    cylVerts.push_back({0.0f, halfH, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f}); // Центр верха
    for (int i = 0; i <= cylSegments; ++i) {
        float angle = 2.0f * PI * i / cylSegments;
        cylVerts.push_back({cosf(angle), halfH, sinf(angle), 0.0f, 1.0f, 0.0f, 0.0f, 0.0f});
    }
    for (int i = 1; i <= cylSegments; ++i) {
        cylIndices.push_back(topCapStartIdx);
        cylIndices.push_back(topCapStartIdx + i);
        cylIndices.push_back(topCapStartIdx + i + 1);
    }

    // 2.3 Нижняя плоская крышка (Нормали строго вниз Y-)
    int bottomCapStartIdx = cylVerts.size();
    cylVerts.push_back({0.0f, -halfH, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f}); // Центр низа
    for (int i = 0; i <= cylSegments; ++i) {
        float angle = 2.0f * PI * i / cylSegments;
        cylVerts.push_back({cosf(angle), -halfH, sinf(angle), 0.0f, -1.0f, 0.0f, 0.0f, 0.0f});
    }
    for (int i = 1; i <= cylSegments; ++i) {
        cylIndices.push_back(bottomCapStartIdx);
        cylIndices.push_back(bottomCapStartIdx + i + 1);
        cylIndices.push_back(bottomCapStartIdx + i);
    }
    result.push_back(Mesh::create(cylVerts, cylIndices));


    // ==========================================
    // 3. КАПСУЛА
    // ==========================================
    std::vector<PosColorVertex> capVerts;
    std::vector<uint16_t> capIndices;
    const int capSegments = 16;
    const int capRings = 8; 
    const float capHeight = 1.0f; 

    for (int r = 0; r <= capRings * 2; ++r) {
        float phi = PI * 0.5f * (float)r / (float)capRings;
        float yOffset = (r <= capRings) ? (capHeight * 0.5f) : (-capHeight * 0.5f);
        if (r > capRings) phi = PI * 0.5f + PI * 0.5f * (float)(r - capRings) / (float)capRings;

        for (int s = 0; s <= capSegments; ++s) {
            float theta = 2.0f * PI * (float)s / (float)capSegments;
            
            // Чистая сферическая координата для нормали
            float nx = sinf(phi) * cosf(theta);
            float ny = cosf(phi);
            float nz = sinf(phi) * sinf(theta);
            
            // Позиция смещается по Y, нормаль — нет
            float x = nx;
            float y = ny + yOffset;
            float z = nz;
            
            capVerts.push_back({x, y, z, nx, ny, nz, 0.0f, 0.0f});
        }
    }
    for (int r = 0; r < capRings * 2; ++r) {
        for (int s = 0; s < capSegments; ++s) {
            int a = r * (capSegments + 1) + s;
            int b = a + 1;
            int c = (r + 1) * (capSegments + 1) + s;
            int d = c + 1;
            capIndices.push_back(a); capIndices.push_back(c); capIndices.push_back(b);
            capIndices.push_back(b); capIndices.push_back(c); capIndices.push_back(d);
        }
    }
    result.push_back(Mesh::create(capVerts, capIndices));


    // ==========================================
    // 4. КОНУС
    // ==========================================
    std::vector<PosColorVertex> coneVerts;
    std::vector<uint16_t> coneIndices;
    const int coneSegments = 20;
    const float coneHeight = 2.0f;
    const float coneRadius = 1.0f;

    // Расчет наклона нормали боковой поверхности
    float slantHeight = sqrtf(coneRadius * coneRadius + coneHeight * coneHeight);
    float ny_side = coneRadius / slantHeight; 
    float n_radial = coneHeight / slantHeight;

    // 4.1 Боковая поверхность конуса
    int sideTipIdx = coneVerts.size();
    // Острие конуса (нормаль смотрит вверх)
    coneVerts.push_back({0.0f, coneHeight * 0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f}); 
    
    for (int i = 0; i <= coneSegments; ++i) {
        float angle = 2.0f * PI * i / coneSegments;
        float c = cosf(angle);
        float s = sinf(angle);
        
        float nx = c * n_radial;
        float nz = s * n_radial;
        coneVerts.push_back({c * coneRadius, -coneHeight * 0.5f, s * coneRadius, nx, ny_side, nz, 0.0f, 0.0f});
    }
    for (int i = 1; i <= coneSegments; ++i) {
        coneIndices.push_back(sideTipIdx);
        coneIndices.push_back(sideTipIdx + i);
        coneIndices.push_back(sideTipIdx + i + 1);
    }
    int baseCenterIdx = coneVerts.size();
    coneVerts.push_back({0.0f, -coneHeight * 0.5f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f});
    for (int i = 0; i <= coneSegments; ++i) {
        float angle = 2.0f * PI * i / coneSegments;
        coneVerts.push_back({cosf(angle) * coneRadius, -coneHeight * 0.5f, sinf(angle) * coneRadius, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f});
    }
    for (int i = 1; i <= coneSegments; ++i) {
        coneIndices.push_back(baseCenterIdx);
        coneIndices.push_back(baseCenterIdx + i + 1);
        coneIndices.push_back(baseCenterIdx + i);
    }
    result.push_back(Mesh::create(coneVerts, coneIndices));

    return result;
}

/*std::vector<Mesh> ImportGLTF(const std::vector<std::byte>& data) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;

    bool success = loader.LoadBinaryFromMemory(
        &model, &err, &warn, 
        reinterpret_cast<const unsigned char*>(data.data()), 
        static_cast<unsigned int>(data.size())
    );

    if (!success) {
        return {}; // Возвращаем пустой вектор при ошибке парсинга
    }

    std::vector<Mesh> loadedMeshes;

    // Вспомогательная лямбда для безопасного чтения буферов glTF
    auto getAttributeData = [](const tinygltf::Model& model, const tinygltf::Primitive& primitive, 
                               const std::string& attribName, const float*& outPtr, size_t& outCount) -> bool {
        auto it = primitive.attributes.find(attribName);
        if (it == primitive.attributes.end()) return false;

        const auto& accessor = model.accessors[it->second];
        const auto& bufferView = model.bufferViews[accessor.bufferView];
        const auto& buffer = model.buffers[bufferView.buffer];

        outPtr = reinterpret_cast<const float*>(&(buffer.data[bufferView.byteOffset + accessor.byteOffset]));
        outCount = accessor.count;
        return true;
    };

    // Обходим абсолютно ВСЕ меши в файле
    for (const auto& gltfMesh : model.meshes) {
        // Каждый меш может состоять из нескольких примитивов (частей геометрии с разными материалами)
        for (const auto& primitive : gltfMesh.primitives) {
            
            const float* posPtr = nullptr;
            const float* normPtr = nullptr;
            const float* uvPtr = nullptr;
            size_t vertexCount = 0;

            if (!getAttributeData(model, primitive, "POSITION", posPtr, vertexCount)) {
                continue; // Пропускаем примитив, если в нем нет позиций вершин
            }

            size_t dummyCount = 0;
            getAttributeData(model, primitive, "NORMAL", normPtr, dummyCount);
            getAttributeData(model, primitive, "TEXCOORD_0", uvPtr, dummyCount);

            // Собираем вершины текущего примитива
            std::vector<PosColorVertex> vertices(vertexCount);
            for (size_t i = 0; i < vertexCount; ++i) {
                vertices[i].x = posPtr[i * 3 + 0];
                vertices[i].y = posPtr[i * 3 + 1];
                vertices[i].z = posPtr[i * 3 + 2];

                if (normPtr) {
                    vertices[i].nx = normPtr[i * 3 + 0];
                    vertices[i].ny = normPtr[i * 3 + 1];
                    vertices[i].nz = normPtr[i * 3 + 2];
                } else {
                    vertices[i].nx = 0.0f; vertices[i].ny = 1.0f; vertices[i].nz = 0.0f;
                }

                if (uvPtr) {
                    vertices[i].u = uvPtr[i * 2 + 0];
                    vertices[i].v = 1.0f - uvPtr[i * 2 + 1]; // Инверсия V для bgfx
                } else {
                    vertices[i].u = 0.0f; vertices[i].v = 0.0f;
                }
            }

            // Собираем индексы текущего примитива
            std::vector<uint16_t> indices;
            if (primitive.indices >= 0) {
                const auto& indexAccessor = model.accessors[primitive.indices];
                const auto& indexBufferView = model.bufferViews[indexAccessor.bufferView];
                const auto& indexBuffer = model.buffers[indexBufferView.buffer];
                const unsigned char* indexData = &(indexBuffer.data[indexBufferView.byteOffset + indexAccessor.byteOffset]);

                indices.resize(indexAccessor.count);
                for (size_t i = 0; i < indexAccessor.count; ++i) {
                    if (indexAccessor.componentType == TINYGLTF_PARAMETER_TYPE_UNSIGNED_SHORT) {
                        indices[i] = reinterpret_cast<const uint16_t*>(indexData)[i];
                    } else if (indexAccessor.componentType == TINYGLTF_PARAMETER_TYPE_UNSIGNED_INT) {
                        indices[i] = static_cast<uint16_t>(reinterpret_cast<const uint32_t*>(indexData)[i]);
                    } else if (indexAccessor.componentType == TINYGLTF_PARAMETER_TYPE_UNSIGNED_BYTE) {
                        indices[i] = static_cast<uint16_t>(indexData[i]);
                    }
                }
            }

            // Создаем bgfx буферы для этой части модели
            Mesh mesh = Mesh::create(vertices, indices);

            // Ищем и загружаем индивидуальную текстуру для этого примитива
            int textureIndex = -1;
            if (primitive.material >= 0) {
                const auto& material = model.materials[primitive.material];
                textureIndex = material.pbrMetallicRoughness.baseColorTexture.index;
            }

            if (textureIndex >= 0 && textureIndex < static_cast<int>(model.textures.size())) {
                const auto& gltfTexture = model.textures[textureIndex];
                const auto& gltfImage = model.images[gltfTexture.source];

                if (gltfImage.component == 4 && gltfImage.bits == 8) {
                    const bgfx::Memory* mem = bgfx::copy(gltfImage.image.data(), static_cast<uint32_t>(gltfImage.image.size()));
                    mesh.texture = bgfx::createTexture2D(
                        static_cast<uint16_t>(gltfImage.width),
                        static_cast<uint16_t>(gltfImage.height),
                        false, 1, bgfx::TextureFormat::RGBA8,
                        BGFX_TEXTURE_NONE | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP,
                        mem
                    );
                }
            }

            // Добавляем готовый подмеш в общий список
            loadedMeshes.push_back(mesh);
        }
    }

    return loadedMeshes;
}*/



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

// Загрузка текстуры (требуется stb_image или аналогичный декодер)
// Если stb_image не используется, вернётся невалидный хэндл
static bgfx::TextureHandle loadTexture(const tinygltf::Model& model, int textureIndex) {
    if (textureIndex < 0 || textureIndex >= static_cast<int>(model.textures.size()))
        return BGFX_INVALID_HANDLE;

    const auto& tex = model.textures[textureIndex];
    if (tex.source < 0 || tex.source >= static_cast<int>(model.images.size()))
        return BGFX_INVALID_HANDLE;

    const auto& image = model.images[tex.source];
    // image.image содержит декодированные пиксели, если tinygltf сам загрузил изображение
    // Обычно требуется предварительно установить загрузчик изображений, иначе image.image пуст.
    // Здесь предполагаем, что данные уже декодированы (например, с помощью stb_image,
    // интегрированной через TinyGLTF::SetImageLoader).
    // Если нет — реализуем свою загрузку:
    if (!image.image.empty()) {
        // Данные уже в image.image — массив байт (RGBA или RGB)
        bgfx::TextureFormat::Enum fmt = (image.component == 4) ? 
            bgfx::TextureFormat::RGBA8 : bgfx::TextureFormat::RGB8;
        return bgfx::createTexture2D(
            image.width, image.height, false, 1, fmt,
            BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP,
            bgfx::copy(image.image.data(), image.image.size())
        );
    }
    // Альтернативно, можно загрузить из сырых данных image.uri (PNG/JPEG)
    // с помощью stb_image или другого декодера. Пример:
    /*
    #ifdef STB_IMAGE_IMPLEMENTATION
    if (!image.uri.empty() && model.buffers.size() > image.bufferView) {
        // Если изображение встроено в буфер
        const auto& bufView = model.bufferViews[image.bufferView];
        const auto& buf = model.buffers[bufView.buffer];
        int w, h, comp;
        stbi_uc* pixels = stbi_load_from_memory(
            buf.data.data() + bufView.byteOffset,
            bufView.byteLength, &w, &h, &comp, 4);
        if (pixels) {
            auto handle = bgfx::createTexture2D(w, h, false, 1, bgfx::TextureFormat::RGBA8,
                BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP,
                bgfx::copy(pixels, w*h*4));
            stbi_image_free(pixels);
            return handle;
        }
    }
    #endif
    */
    return BGFX_INVALID_HANDLE;
}

std::vector<Mesh> ImportGLTF(const std::vector<std::byte>& data) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;

    bool success = loader.LoadBinaryFromMemory(
        &model, &err, &warn,
        reinterpret_cast<const unsigned char*>(data.data()),
        static_cast<unsigned int>(data.size())
    );

    if (!success) {
        return {};
    }

    std::vector<Mesh> loadedMeshes;

    // Проходим по всем мешам модели
    for (const auto& mesh : model.meshes) {
        // Каждый меш может состоять из нескольких примитивов
        for (const auto& primitive : mesh.primitives) {
            // Извлекаем позиции
            auto posIt = primitive.attributes.find("POSITION");
            if (posIt == primitive.attributes.end()) continue; // без позиций пропускаем

            std::vector<float> positions = getAccessorFloats(model, posIt->second);
            if (positions.empty()) continue;

            size_t vertexCount = positions.size() / 3;

            // Нормали (если есть)
            std::vector<float> normals;
            auto nrmIt = primitive.attributes.find("NORMAL");
            if (nrmIt != primitive.attributes.end()) {
                normals = getAccessorFloats(model, nrmIt->second);
            }
            // Если нормалей нет, заполним нулями
            if (normals.size() < vertexCount * 3) {
                normals.resize(vertexCount * 3, 0.0f);
            }

            // Текстурные координаты (если есть)
            std::vector<float> texcoords;
            auto tcIt = primitive.attributes.find("TEXCOORD_0");
            if (tcIt != primitive.attributes.end()) {
                texcoords = getAccessorFloats(model, tcIt->second);
            }
            if (texcoords.size() < vertexCount * 2) {
                texcoords.resize(vertexCount * 2, 0.0f);
            }

            // Собираем вершины в структуру PosColorVertex
            std::vector<PosColorVertex> vertices;
            vertices.reserve(vertexCount);
            for (size_t i = 0; i < vertexCount; ++i) {
                PosColorVertex v;
                v.x  = positions[3*i + 0];
                v.y  = positions[3*i + 1];
                v.z  = positions[3*i + 2];
                v.nx = normals[3*i + 0];
                v.ny = normals[3*i + 1];
                v.nz = normals[3*i + 2];
                v.u  = texcoords[2*i + 0];
                v.v  = texcoords[2*i + 1];
                vertices.push_back(v);
            }

            // Индексы
            std::vector<uint32_t> indices32 = getAccessorIndices(model, primitive.indices);
            if (indices32.empty()) {
                // Если индексов нет, создаём неиндексированный меш (не предусмотрено)
                // Можно эмулировать индексы 0,1,2...
                continue;
            }

            // Проверяем, помещаются ли индексы в 16 бит
            bool need32bit = false;
            for (uint32_t idx : indices32) {
                if (idx > 65535) { need32bit = true; break; }
            }

            Mesh newMesh;
            if (need32bit) {
                // Используем 32-битный индексный буфер
                newMesh = Mesh::create(vertices, indices32);
            } else {
                // Преобразуем в uint16_t и создаём как обычно
                std::vector<uint16_t> indices16;
                indices16.reserve(indices32.size());
                for (uint32_t idx : indices32)
                    indices16.push_back(static_cast<uint16_t>(idx));
                newMesh = Mesh::create(vertices, indices16);
            }

            // Текстура (если есть материал и текстура baseColor)
            if (primitive.material >= 0 && primitive.material < static_cast<int>(model.materials.size())) {
                const auto& mat = model.materials[primitive.material];
                int baseColorTexIdx = mat.pbrMetallicRoughness.baseColorTexture.index;
                if (baseColorTexIdx >= 0) {
                    newMesh.texture = loadTexture(model, baseColorTexIdx);
                }
            }

            loadedMeshes.push_back(std::move(newMesh));
        }
    }

    return loadedMeshes;
}