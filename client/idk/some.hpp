#pragma once

#include <bgfx/bgfx.h>
#include <vector>
#include <cmath>
#include <cstdint>
#include <unordered_set>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>

#include "../../engine/tinygltf.hpp"

#include "values.hpp"
#include "BoneMap.hpp"
#include "GenerateMipMaps.hpp"
#include "flags.hpp"
extern bgfx::UniformHandle u_MeshGlobalTransform;
extern bgfx::UniformHandle u_MeshParams;
extern bgfx::UniformHandle u_MeshSkinningParams;
extern bgfx::UniformHandle s_MeshTexture;
extern bgfx::UniformHandle s_MeshMaterialMap;
extern bgfx::UniformHandle s_MeshNormalMap;
extern bgfx::UniformHandle s_MeshEmissiveMap;
extern bgfx::UniformHandle u_MeshEmissiveFactor;
extern bgfx::UniformHandle s_MorphsPosTex;
extern bgfx::UniformHandle s_MorphsNrmTex;

#include "Vertices.hpp"

extern bgfx::VertexBufferHandle s_quadVB;
extern bgfx::IndexBufferHandle s_quadIB;


enum MeshFlags : uint8_t {
    HasTexture = 1 << 0,
    HasMaterialMap = 1 << 1,
    HasNormalMap = 1 << 2,
    HasEmissiveMap = 1 << 3,
    HasTextureMipmaps = 1 << 4
};

struct ImportedToMipuWorldModel; // Опережающее объявление
struct Mesh {
    // Вершины и индексы
    bgfx::VertexBufferHandle vert = BGFX_INVALID_HANDLE;
    bgfx::IndexBufferHandle indx = BGFX_INVALID_HANDLE;

    // Привязанные к мешу текстуры(если присутствовали метариалы)
    bgfx::TextureHandle texture = BGFX_INVALID_HANDLE;     // альбедо, или просто текстура
    bgfx::TextureHandle materialMap = BGFX_INVALID_HANDLE; // текстура материала формата metallic-roughness
    bgfx::TextureHandle normalMap = BGFX_INVALID_HANDLE;   // карта нормалей
    bgfx::TextureHandle emissiveMap = BGFX_INVALID_HANDLE; // карта самосвечения/излучения
    float emissiveFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};    // фактор самоизлучения. Я не знаю, используется ли четвертый канал, но bgfx в юниформах обычно принимает тоьлко vec4 или sampler

    TextureMipmaps* mipmaps = nullptr;
    // Мипмапы

    glm::mat4 globalTransform = glm::mat4(1.0f);
    glm::mat4 invGlobalTransform = glm::mat4(1.0f); // Важно, для скиннинга

    // Скиннинг
    bool hasSkinning = false;
    std::unordered_set<uint16_t> skinningIndices;
    uint16_t numBones;
    uint16_t maxSkinningIndice;
    int skinIndex = -1;

    // Морфы (или ключи формы, или как называют в Blender - Blend keys или как-то там)
    bool hasMorphs = false;
    uint16_t morphCount = 0;
    bgfx::TextureHandle morphPosTex = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle morphNrmTex = BGFX_INVALID_HANDLE;


    // Карта костей
    // И для костей, и для морфов
    // Первая карта для инстансов, вторая карта для прозрачных инстансов
    BoneMap::BoneMapEntity boneMaps[2] = { };


    ImportedToMipuWorldModel* importedModelParent = nullptr;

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


    void set(bool setUniforms = true, bool rigged = true, bool morphed = true) const {
        bgfx::setVertexBuffer(0, vert);
        bgfx::setIndexBuffer(indx);

        if (setUniforms) {
            // На всякий случай автоматически буду устанавливать матрицу
            // Но для геометрических примитивов он не нужен(ну или трансформация просто будет нулевой, не критично)
            // а в примитивных шейдерах юниформа глобальной трансформацции более не используется
            bgfx::setUniform(u_MeshGlobalTransform, glm::value_ptr(globalTransform));


            
            if (morphed && hasMorphs) {
                bgfx::setTexture(5, s_MorphsPosTex, morphPosTex);
                bgfx::setTexture(6, s_MorphsNrmTex, morphNrmTex);
            }
          
            float meshSkinningData[4] = { // mpclient.exe caused an Access Violation at location 00007FFE2F85155E in module aticfx64.dll Reading from location 000001A2E76853D0.
                rigged && hasSkinning ? 1.0f : 0.0f,
                rigged && hasSkinning ? static_cast<float>(numBones) : 0.0f,
                morphed && hasMorphs ? 1.0f : 0.0f, 
                morphed && hasMorphs ? static_cast<float>(morphCount) : 0.0f
            };


            uint32_t meshFlags = 0;

            if (bgfx::isValid(texture)) meshFlags |= MeshFlags::HasTexture;
            if (bgfx::isValid(materialMap)) meshFlags |= MeshFlags::HasMaterialMap;
            if (bgfx::isValid(normalMap)) meshFlags |= MeshFlags::HasNormalMap;
            if (bgfx::isValid(emissiveMap)) meshFlags |= MeshFlags::HasEmissiveMap;
            // мипмапы для texture
            // if (...) meshFlags |= MeshFlags::HasTextureMipmaps;
            if (mipmaps != nullptr && mipmaps->ready) {
                meshFlags |= MeshFlags::HasTextureMipmaps;
                mipmaps->readyUniforms(7);
            }

            // Проблема:
            // Битовые маски могут быть нестабильны при передаче в GPU
            // особенно через bgfx, который из-за своей кроссплатформенности
            // передает только 32-битные float
            // На самом деле я не знаю, безоасно ли, или нет
            // Но я добавлю что-то что-то

            float meshData[4] = {
                std::bit_cast<float>(0x3F800000u | meshFlags),
                0.0f,0.0f,
                (emissiveFactor[0] > 0.0f || emissiveFactor[1] > 0.0f || emissiveFactor[2] > 0.0f) ? 1.0f : 0.0f,
            };

            bgfx::setUniform(u_MeshParams, meshData);
            bgfx::setUniform(u_MeshSkinningParams, meshSkinningData);

            if (bgfx::isValid(texture)) {
                bgfx::setTexture(0, s_MeshTexture, texture);
            }
            if (bgfx::isValid(materialMap)) {
                bgfx::setTexture(1, s_MeshMaterialMap, materialMap);
            }
            if (bgfx::isValid(normalMap)) {
                bgfx::setTexture(2, s_MeshNormalMap, normalMap);
            }
            if (bgfx::isValid(emissiveMap)) {
                bgfx::setTexture(3, s_MeshEmissiveMap, emissiveMap);
                bgfx::setUniform(u_MeshEmissiveFactor, emissiveFactor);
            }
        }
    }
    void destroy() {
        #define d(X) if (bgfx::isValid(X)) bgfx::destroy(X)

        d(texture);
        d(materialMap);
        d(normalMap);
        d(emissiveMap);
        d(morphPosTex);
        d(morphNrmTex);

        d(vert);
        d(indx);


        #undef d

        if (mipmaps != nullptr) {
            delete mipmaps;
            mipmaps = nullptr;
        }
    }
};

void initQuad() {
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


void initiliazePrimitives(std::vector<Mesh>& result) {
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
        {-1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 0
        { 1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 1
        {-1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 2
        { 1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 3

        // Задняя грань (Нормаль Z-)
        { 1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 4
        {-1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 5
        { 1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 6
        {-1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 7

        // Верхняя грань (Нормаль Y+)
        {-1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 8
        { 1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 9
        {-1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 10
        { 1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 11

        // Нижняя грань (Нормаль Y-)
        {-1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 12
        { 1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 13
        {-1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 14
        { 1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 15

        // Правая грань (Нормаль X+)
        { 1.0f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 16
        { 1.0f,  1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 17
        { 1.0f, -1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 18
        { 1.0f, -1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 19

        // Левая грань (Нормаль X-)
        {-1.0f,  1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 20
        {-1.0f,  1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 21
        {-1.0f, -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, // 22
        {-1.0f, -1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}  // 23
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
            
            sphereVerts.push_back({x, y, z, x, y, z, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f});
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
        cylVerts.push_back({x,  halfH, z, x, 0.0f, z, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}); // Верх боковины
        cylVerts.push_back({x, -halfH, z, x, 0.0f, z, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}); // Ниж боковины
    }
    for (int i = 0; i < cylSegments; ++i) {
        int start = i * 2;
        cylIndices.push_back(start); cylIndices.push_back(start + 1); cylIndices.push_back(start + 2);
        cylIndices.push_back(start + 1); cylIndices.push_back(start + 3); cylIndices.push_back(start + 2);
    }

    // 2.2 Верхняя плоская крышка (Нормали строго вверх Y+)
    int topCapStartIdx = cylVerts.size();
    cylVerts.push_back({0.0f, halfH, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}); // Центр верха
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
    cylVerts.push_back({0.0f, -halfH, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}); // Центр низа
    for (int i = 0; i <= cylSegments; ++i) {
        float angle = 2.0f * PI * i / cylSegments;
        cylVerts.push_back({cosf(angle), -halfH, sinf(angle), 0.0f, -1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f});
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
            
            capVerts.push_back({x, y, z, nx, ny, nz, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f});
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
    coneVerts.push_back({0.0f, coneHeight * 0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}); 
    
    for (int i = 0; i <= coneSegments; ++i) {
        float angle = 2.0f * PI * i / coneSegments;
        float c = cosf(angle);
        float s = sinf(angle);
        
        float nx = c * n_radial;
        float nz = s * n_radial;
        coneVerts.push_back({c * coneRadius, -coneHeight * 0.5f, s * coneRadius, nx, ny_side, nz, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f});
    }
    for (int i = 1; i <= coneSegments; ++i) {
        coneIndices.push_back(sideTipIdx);
        coneIndices.push_back(sideTipIdx + i);
        coneIndices.push_back(sideTipIdx + i + 1);
    }
    int baseCenterIdx = coneVerts.size();
    coneVerts.push_back({0.0f, -coneHeight * 0.5f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f});
    for (int i = 0; i <= coneSegments; ++i) {
        float angle = 2.0f * PI * i / coneSegments;
        coneVerts.push_back({cosf(angle) * coneRadius, -coneHeight * 0.5f, sinf(angle) * coneRadius, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f});
    }
    for (int i = 1; i <= coneSegments; ++i) {
        coneIndices.push_back(baseCenterIdx);
        coneIndices.push_back(baseCenterIdx + i + 1);
        coneIndices.push_back(baseCenterIdx + i);
    }
    result.push_back(Mesh::create(coneVerts, coneIndices));
}









// Всякая вспомогательная структура
// Скиннинг
/*struct SkinningVertex {
    unsigned int joints[4]; // ID костей
    float weights[4];       // Веса костей
}; не используется*/

// Острожно!! Высокая концетрация нейрослопа
// И много тяжелого непонятного
// мусора


namespace Skinning {

struct Bone {
    std::string name;
    int nodeIndex = -1;
    int jointIndex = -1;
    int parentIndex = -1;

    // Локальная TRS-трансформация
    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f}; // (w, x, y, z)
    glm::vec3 scale{1.0f};

    glm::mat4 invBindMatrix{1.0f};

    glm::mat4 bindParentNodeWorld = glm::mat4(1.0f);

    glm::mat4 localTransform{1.0f}; // Трансформация самой кости
    glm::mat4 globalTransform{1.0f}; // Глобальная трансформация кости
};

struct Skeleton {
    std::vector<Bone> bones;
    std::map<int, int> nodeToJoint; // nodeIndex -> jointIndex
    std::vector<int> topologicalOrder; 
    

glm::mat4 getGlobalDynamicBoneTransform(
    int boneID, 
    const std::unordered_map<int, glm::mat4>& transforms,
    const glm::mat4& invMeshTransform
) const {
    if (boneID >= static_cast<int>(bones.size())) return glm::mat4(1.0f);

    const Bone& bone = bones[boneID];
    auto it1 = transforms.find(boneID);

    // Если есть динамический Instance*, берем его; иначе берем базовую localTransform из glTF
    glm::mat4 result = (it1 != transforms.end()) ? it1->second : bone.localTransform;

    int parent = bone.parentIndex;
    while (parent > -1 && parent < static_cast<int>(bones.size())) {
        const Bone& parentBone = bones[parent];
        auto it2 = transforms.find(parent);

        glm::mat4 l = (it2 != transforms.end()) ? it2->second : parentBone.localTransform;
        result = l * result;

        parent = parentBone.parentIndex;
    }

    return invMeshTransform * result * bone.invBindMatrix;
}

    // 1. Обновление иерархии костей (Forward Kinematics)
    void updateTransforms() {
        for (size_t i = 0; i < bones.size(); ++i) {
            Bone& bone = bones[i];

            // Вычисляем локальную матрицу T * R * S
            glm::mat4 T = glm::translate(glm::mat4(1.0f), bone.translation);
            glm::mat4 R = glm::mat4_cast(bone.rotation);
            glm::mat4 S = glm::scale(glm::mat4(1.0f), bone.scale);

            bone.localTransform = T * R * S;

            // Расчет глобальной матрицы относительно родителя в скелете
            if (bone.parentIndex >= 0 && bone.parentIndex < static_cast<int>(bones.size())) {
                bone.globalTransform = bones[bone.parentIndex].globalTransform * bone.localTransform;
            } else {
                bone.globalTransform = bone.localTransform;
            }
        }
    }

    // 2. Генерация палитры матриц для шейдера (перевод в локальное пространство меша)
    std::vector<glm::mat4> getFinalSkinningMatrices(const glm::mat4& meshGlobalTransform) const {
        std::vector<glm::mat4> finalMatrices(bones.size());
        glm::mat4 invMeshTransform = glm::inverse(meshGlobalTransform);

        for (size_t i = 0; i < bones.size(); ++i) {
            // Формула: MeshLocal -> JointBind -> JointWorld -> MeshLocal
            finalMatrices[i] = invMeshTransform * bones[i].globalTransform * bones[i].invBindMatrix;
        }

        return finalMatrices;
    }
};

};

struct ImportedToMipuWorldModel {
    std::vector<Mesh> meshes;
    std::vector<Skinning::Skeleton> skeletons; 

    ~ImportedToMipuWorldModel() {
        for (auto& a : meshes) {
            a.destroy();
        }
    }
};

// Всё, что щас внизу - импорт GLB-моделей


// Загрузка текстуры (требуется stb_image или аналогичный декодер)
// Если stb_image не используется, вернётся невалидный хэндл

std::vector<glm::mat4> getInverseBindMatrices(const tinygltf::Model& model, const tinygltf::Skin& skin) {
    std::vector<glm::mat4> invBindMatrices(skin.joints.size(), glm::mat4(1.0f));

    if (skin.inverseBindMatrices < 0) {
        return invBindMatrices; // Матрицы не заданы, возвращаем единичные
    }

    const tinygltf::Accessor& accessor = model.accessors[skin.inverseBindMatrices];
    const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
    const tinygltf::Buffer& buffer = model.buffers[bufferView.buffer];

    // Учитываем byteOffset как аксессора, так и bufferView
    const float* data = reinterpret_cast<const float*>(
        &buffer.data[accessor.byteOffset + bufferView.byteOffset]
    );

    for (size_t i = 0; i < accessor.count; ++i) {
        // glTF использует column-major порядок матриц 4x4, как и GLM
        invBindMatrices[i] = glm::make_mat4(data + i * 16);
    }

    return invBindMatrices;
}

Skinning::Skeleton buildSkeleton(const tinygltf::Model& model, const tinygltf::Skin& skin) {
    std::vector<glm::mat4> invBindMatrices = getInverseBindMatrices(model, skin);
    Skinning::Skeleton skeleton;
    skeleton.bones.resize(skin.joints.size());

    // 1. Карта быстрых индексов: nodeIndex -> jointIndex
    for (size_t j = 0; j < skin.joints.size(); ++j) {
        skeleton.nodeToJoint[skin.joints[j]] = static_cast<int>(j);
    }

    // 2. Карта всех родителей в сцене: nodeIndex -> parentNodeIndex
    std::map<int, int> nodeParents;
    for (size_t i = 0; i < model.nodes.size(); ++i) {
        for (int childIndex : model.nodes[i].children) {
            nodeParents[childIndex] = static_cast<int>(i);
        }
    }

    // 3. Заполнение данных костей
    for (size_t i = 0; i < skin.joints.size(); ++i) {
        int nodeIdx = skin.joints[i];
        const tinygltf::Node& node = model.nodes[nodeIdx];

        Skinning::Bone& bone = skeleton.bones[i];
        bone.name = node.name;
        bone.nodeIndex = nodeIdx;
        bone.jointIndex = static_cast<int>(i);
        bone.invBindMatrix = invBindMatrices[i];

        // Поиск родительской кости (поднимаемся вверх по дереву нод, пока не найдем ноду-кость)
        bone.parentIndex = -1;
        int currParentNode = nodeParents.count(nodeIdx) ? nodeParents[nodeIdx] : -1;
        while (currParentNode != -1) {
            if (skeleton.nodeToJoint.count(currParentNode)) {
                bone.parentIndex = skeleton.nodeToJoint[currParentNode];
                break;
            }
            currParentNode = nodeParents.count(currParentNode) ? nodeParents[currParentNode] : -1;
        }

        // Извлечение локальной трансформации (TRS или Matrix)
        if (node.matrix.size() == 16) {
            glm::mat4 mat = glm::make_mat4(node.matrix.data());
            glm::vec3 skew;
            glm::vec4 perspective;
            glm::decompose(mat, bone.scale, bone.rotation, bone.translation, skew, perspective);
        } else {
            if (node.translation.size() == 3) {
                bone.translation = glm::vec3(node.translation[0], node.translation[1], node.translation[2]);
            }
            if (node.rotation.size() == 4) {
                // glTF: [x, y, z, w] -> GLM quat: (w, x, y, z)
                bone.rotation = glm::quat(
                    static_cast<float>(node.rotation[3]),
                    static_cast<float>(node.rotation[0]),
                    static_cast<float>(node.rotation[1]),
                    static_cast<float>(node.rotation[2])
                );
            }
            if (node.scale.size() == 3) {
                bone.scale = glm::vec3(node.scale[0], node.scale[1], node.scale[2]);
            }
        }
    }

    skeleton.topologicalOrder.resize(skeleton.bones.size());
    std::iota(skeleton.topologicalOrder.begin(), skeleton.topologicalOrder.end(), 0);

    auto depth = [&](int i) {
        int d = 0;
        int p = skeleton.bones[i].parentIndex;
        while (p >= 0) { d++; p = skeleton.bones[p].parentIndex; }
        return d;
    };

    std::sort(skeleton.topologicalOrder.begin(), skeleton.topologicalOrder.end(),
        [&](int a, int b) { return depth(a) < depth(b); });

std::unordered_map<int, glm::mat4> nodeWorld;
std::function<glm::mat4(int)> calcNodeWorld = [&](int nodeIdx) -> glm::mat4 {
    auto it = nodeWorld.find(nodeIdx);
    if (it != nodeWorld.end()) return it->second;
    glm::mat4 local = getLocalTransform(model.nodes[nodeIdx]);
    auto pit = nodeParents.find(nodeIdx);
    glm::mat4 w = (pit != nodeParents.end())
                ? calcNodeWorld(pit->second) * local
                : local;
    nodeWorld[nodeIdx] = w;
    return w;
};

for (auto& b : skeleton.bones) {
    auto pit = nodeParents.find(b.nodeIndex);
    b.bindParentNodeWorld = (pit != nodeParents.end())
                          ? calcNodeWorld(pit->second)
                          : glm::mat4(1.0f);
}


    // Первичный расчет глобальных матриц для позы по умолчанию
    skeleton.updateTransforms();

    return skeleton;
}

// Читает VEC3-float аксессор (POSITION/NORMAL дельту) в плотный массив count*3.
// Поддерживает sparse. Возвращает vertexCount*3 floats (недостающее = 0).
static std::vector<float> getMorphAccessorFloats(
    const tinygltf::Model& model, int accessorIndex, size_t vertexCount)
{
    std::vector<float> out(vertexCount * 3, 0.0f);
    if (accessorIndex < 0 ||
        accessorIndex >= static_cast<int>(model.accessors.size()))
        return out;

    const auto& acc = model.accessors[accessorIndex];
    if (acc.count == 0) return out;

    // По спецификации glTF морф-таргеты POSITION/NORMAL/TANGENT — всегда FLOAT.
    // На всякий случай не доверяем битым файлам.
    if (acc.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT)
        return out;

    // 1) База из bufferView (может отсутствовать у полностью sparse-аксессора)
    if (acc.bufferView >= 0 &&
        acc.bufferView < static_cast<int>(model.bufferViews.size()))
    {
        const auto& view = model.bufferViews[acc.bufferView];
        if (view.buffer >= 0 &&
            view.buffer < static_cast<int>(model.buffers.size()))
        {
            const auto& buf = model.buffers[view.buffer];
            const uint8_t* base = buf.data.data() + view.byteOffset + acc.byteOffset;

            size_t stride = view.byteStride ? view.byteStride : 3 * sizeof(float);
            const size_t n = std::min<size_t>(acc.count, vertexCount);
            for (size_t i = 0; i < n; ++i) {
                std::memcpy(&out[i * 3], base + i * stride, 3 * sizeof(float));
            }
        }
    }

    // 2) Sparse-оверрайды
    if (acc.sparse.isSparse) {
        const auto& sp = acc.sparse;

        const auto& iAcc  = sp.indices;
        const auto& iView = model.bufferViews[iAcc.bufferView];
        const auto& iBuf  = model.buffers[iView.buffer];
        const uint8_t* iBase =
            iBuf.data.data() + iView.byteOffset + iAcc.byteOffset;
        const size_t iStride = iView.byteStride
            ? iView.byteStride
            : tinygltf::GetComponentSizeInBytes(iAcc.componentType);

        const auto& vAcc  = sp.values;
        const auto& vView = model.bufferViews[vAcc.bufferView];
        const auto& vBuf  = model.buffers[vView.buffer];
        const uint8_t* vBase =
            vBuf.data.data() + vView.byteOffset + vAcc.byteOffset;
        // Sparse values для VEC3-float идут плотно (12 байт), byteStride обычно 0.
        const size_t vStride = vView.byteStride ? vView.byteStride
                                                : 3 * sizeof(float);

        for (size_t i = 0; i < sp.count; ++i) {
            uint32_t vi = 0;
            const uint8_t* ip = iBase + i * iStride;
            switch (iAcc.componentType) {
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                    vi = *reinterpret_cast<const uint8_t*>(ip);  break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                    vi = *reinterpret_cast<const uint16_t*>(ip); break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                    vi = *reinterpret_cast<const uint32_t*>(ip); break;
                default: continue;
            }
            if (vi >= vertexCount) continue;
            std::memcpy(&out[vi * 3], vBase + i * vStride, 3 * sizeof(float));
        }
    }
    return out;
}

// layers = morphCount, каждый слой = дельты всех вершин для одного морфа.
// ВАЖНО: шейдер должен сэмплить это как SAMPLER2DARRAY.
static bgfx::TextureHandle createMorphTexture(
    const std::vector<std::vector<float>>& deltas, size_t vertexCount)
{
    if (deltas.empty() || vertexCount == 0 || vertexCount > 0xFFFF)
        return BGFX_INVALID_HANDLE;

    const uint32_t w = static_cast<uint32_t>(vertexCount);
    const uint16_t layers = static_cast<uint16_t>(deltas.size());

    const uint64_t flags = BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;

    // Проверка поддержки RGBA32F-текстур (без учёта layers — isTextureValid
    // не умеет проверять array-текстуры, поэтому проверяем только формат):
    const bgfx::Caps* caps = bgfx::getCaps();
    if (!caps || !(caps->formats[bgfx::TextureFormat::RGBA32F] & BGFX_CAPS_FORMAT_TEXTURE_2D))
        return BGFX_INVALID_HANDLE;

    std::vector<float> packed(static_cast<size_t>(w) * layers * 4, 0.0f);
    for (uint16_t k = 0; k < layers; ++k) {
        const std::vector<float>& src = deltas[k];
        const size_t srcVerts = src.size() / 3;
        const size_t n = std::min<size_t>(srcVerts, w);
        for (size_t v = 0; v < n; ++v) {
            const size_t d = (static_cast<size_t>(k) * w + v) * 4;
            packed[d + 0] = src[v * 3 + 0];
            packed[d + 1] = src[v * 3 + 1];
            packed[d + 2] = src[v * 3 + 2];
            packed[d + 3] = 0.0f;
        }
    }

    const bgfx::Memory* mem = bgfx::copy(
        packed.data(), static_cast<uint32_t>(packed.size() * sizeof(float)));

    return bgfx::createTexture2D(
        w, 1, false, layers,
        bgfx::TextureFormat::RGBA32F,
        flags, mem);
}

static bgfx::TextureHandle loadTexture(
        const tinygltf::Model& model,
        int textureIndex,
        bool sRGBMode = false,
        TextureMipmaps* mipmaps = nullptr
    ) {
    if (textureIndex < 0 || textureIndex >= static_cast<int>(model.textures.size()))
        return BGFX_INVALID_HANDLE;

    const auto& tex = model.textures[textureIndex];
    if (tex.source < 0 || tex.source >= static_cast<int>(model.images.size()))
        return BGFX_INVALID_HANDLE;

    const auto& image = model.images[tex.source];
    if (!image.image.empty()) {
        std::vector<unsigned char> rgbaDatIfNeeded;
        
        unsigned char* src = const_cast<unsigned char*>(image.image.data()); // const usigned char*, перевожу в uint8_t
        auto size = image.image.size();

        auto fmt = bgfx::TextureFormat::RGBA8;

        // Перевожу в RGBA8, у меня нету гарантии, что каналов будет 3 или 4, или меньше

        if (image.component > 0 && image.component < 4) {
            const size_t pixelCount = image.image.size() / image.component;
            rgbaDatIfNeeded.reserve(pixelCount * 4);

            for (size_t i = 0; i < pixelCount; ++i) {
                if (image.component == 1) {
                    uint8_t g = src[0];
                    rgbaDatIfNeeded.insert(rgbaDatIfNeeded.end(), {g, g, g, 255});
                } 
                else if (image.component == 2) {
                    uint8_t g = src[0];
                    uint8_t a = src[1];
                    rgbaDatIfNeeded.insert(rgbaDatIfNeeded.end(), {g, g, g, a});
                } 
                else if (image.component == 3) {
                    rgbaDatIfNeeded.insert(rgbaDatIfNeeded.end(), {src[0], src[1], src[2], 255});
                }
                src += image.component;
            }


            src = rgbaDatIfNeeded.data();
            size = rgbaDatIfNeeded.size();
        }

        // По умолчанию ставим REPEAT (в bgfx это отсутствие флагов CLAMP)
        uint64_t flags = BGFX_SAMPLER_NONE; 

        // Если в gltf файле указаны конкретные настройки сэмплера
        if (tex.sampler >= 0 && tex.sampler < static_cast<int>(model.samplers.size())) {
            const auto& sampler = model.samplers[tex.sampler];
            
            // Проверяем режим по оси U (S)
            if (sampler.wrapS == 33071) { // 33071 — это GL_CLAMP_TO_EDGE
                flags |= BGFX_SAMPLER_U_CLAMP;
            } else if (sampler.wrapS == 33648) { // 33648 — это GL_MIRRORED_REPEAT
                flags |= BGFX_SAMPLER_U_MIRROR;
            }

            // Проверяем режим по оси V (T)
            if (sampler.wrapT == 33071) {
                flags |= BGFX_SAMPLER_V_CLAMP;
            } else if (sampler.wrapT == 33648) {
                flags |= BGFX_SAMPLER_V_MIRROR;
            }
        }
        if (sRGBMode) flags |= BGFX_TEXTURE_SRGB;



        if (mipmaps != nullptr) {
            flags |= MWC_SUPPORT_MIPMAPS;
            auto result = bgfx::createTexture2D(
                image.width, image.height, true, 1, fmt,
                flags,
                nullptr
            );

            bgfx::updateTexture2D(
                result,
                0, // _layer = 0
                0, // _mip = 0 (пишем только в нулевой уровень)
                0, 0, // _x = 0, _y = 0
                image.width,
                image.height,
                bgfx::copy(src, size)
            );

            
            TextureMipmaps::deferOrGenerate({
                mipmaps,
                result,
                (uint16_t)image.width,
                (uint16_t)image.height
            });

            return result;
        } else {
            return bgfx::createTexture2D(
                image.width, image.height, false, 1, fmt,
                flags,
                bgfx::copy(src, size)
            );
        }
    }
    return BGFX_INVALID_HANDLE;
}


// Рекурсивная функция обхода дерева нод
static void processNode(
    const tinygltf::Model& model,
    int nodeIdx,
    const glm::mat4& parentTransform,
    std::vector<Mesh>& loadedMeshes,
    ImportedToMipuWorldModel* parent
) 
{
    if (nodeIdx < 0 || nodeIdx >= static_cast<int>(model.nodes.size())) return;
    std::unordered_map<int, bgfx::TextureHandle> texturesByIndex; // Кэш при использовании одинаковых индексов

    // Включает режим sRGB для альбедо-текстур
    // Однако она ведёт себя довольно странно в bgfx
    // Может и не пирвык
    // Включайте для проверки , если оно вам нужно
    static bool enableSRGBMode = false;

    const auto& node = model.nodes[nodeIdx];
    
    // Вычисляем глобальную матрицу для текущей ноды
    glm::mat4 globalTransform = parentTransform * getLocalTransform(node);



    // Если к этой ноде привязан меш, обрабатываем его
    if (node.mesh >= 0 && node.mesh < static_cast<int>(model.meshes.size())) {
        int nodeSkinIndex = node.skin;
        const auto& mesh = model.meshes[node.mesh];

        // Матрица для трансформации нормалей (обратная транспонированная)
        // Нужна, чтобы при неравномерном масштабировании (например, по оси X) нормали не ломались
        glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(globalTransform)));

        for (const auto& primitive : mesh.primitives) {
            auto posIt = primitive.attributes.find("POSITION");
            if (posIt == primitive.attributes.end()) continue;

            std::vector<float> positions = getAccessorFloats(model, posIt->second);
            if (positions.empty()) continue;

            size_t vertexCount = positions.size() / 3;

            std::vector<float> normals;
            auto nrmIt = primitive.attributes.find("NORMAL");
            if (nrmIt != primitive.attributes.end()) {
                normals = getAccessorFloats(model, nrmIt->second);
            }
            if (normals.size() < vertexCount * 3) {
                normals.resize(vertexCount * 3, 0.0f);
            }

            std::vector<float> texcoords;
            auto tcIt = primitive.attributes.find("TEXCOORD_0");
            if (tcIt != primitive.attributes.end()) {
                texcoords = getAccessorFloats(model, tcIt->second);
            }
            if (texcoords.size() < vertexCount * 2) {
                texcoords.resize(vertexCount * 2, 0.0f);
            }





            // Скиннинг
            bool hasSkinning = true;
            std::unordered_set<uint16_t> skinningIndices;
            uint16_t maxSkinningIndice = 0;

            auto joints = primitive.attributes.find("JOINTS_0");
            auto weights = primitive.attributes.find("WEIGHTS_0");

            const unsigned char* jointDataPtr = nullptr;
            const unsigned char* weightDataPtr = nullptr;
            size_t jointStride = 0;
            size_t weightStride = 0;
            int jointComponentType = 0;
            int weightComponentType = 0;
            bool weightNormalized = false;

            if (joints != primitive.attributes.end() && weights != primitive.attributes.end()) {
                const tinygltf::Accessor& jointAccessor = model.accessors[joints->second];
                const tinygltf::Accessor& weightAccessor = model.accessors[weights->second];

                const tinygltf::BufferView& jointView = model.bufferViews[jointAccessor.bufferView];
                const tinygltf::BufferView& weightView = model.bufferViews[weightAccessor.bufferView];

                const tinygltf::Buffer& jointBuffer = model.buffers[jointView.buffer];
                const tinygltf::Buffer& weightBuffer = model.buffers[weightView.buffer];

                jointDataPtr = jointBuffer.data.data() + jointView.byteOffset + jointAccessor.byteOffset;
                weightDataPtr = weightBuffer.data.data() + weightView.byteOffset + weightAccessor.byteOffset;

                jointStride = jointAccessor.ByteStride(jointView);
                weightStride = weightAccessor.ByteStride(weightView);
    
                jointComponentType = jointAccessor.componentType;
                weightComponentType = weightAccessor.componentType;
                weightNormalized = weightAccessor.normalized;
            } else {
                hasSkinning = false;
            }

            std::vector<PosColorVertex> vertices;
            vertices.reserve(vertexCount);

            for (size_t i = 0; i < vertexCount; ++i) {
                PosColorVertex v;

                v.x = positions[3*i + 0];
                v.y = positions[3*i + 1];
                v.z = positions[3*i + 2];

                v.nx = normals[3*i + 0];
                v.ny = normals[3*i + 1];
                v.nz = normals[3*i + 2];

                v.u = texcoords[2*i + 0];
                v.v = texcoords[2*i + 1];

                // Скиннинг
                if (hasSkinning) {
                    // Кости
                    const unsigned char* currentJointPtr = jointDataPtr + (i * jointStride);
                    if (jointComponentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                        const uint16_t* buf = reinterpret_cast<const uint16_t*>(currentJointPtr);
                        v.i1 = static_cast<float>(buf[0]);
                        v.i2 = static_cast<float>(buf[1]);
                        v.i3 = static_cast<float>(buf[2]);
                        v.i4 = static_cast<float>(buf[3]);
                    } else if (jointComponentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE) {
                        const uint8_t* buf = reinterpret_cast<const uint8_t*>(currentJointPtr);
                        v.i1 = static_cast<float>(buf[0]);
                        v.i2 = static_cast<float>(buf[1]);
                        v.i3 = static_cast<float>(buf[2]);
                        v.i4 = static_cast<float>(buf[3]);
                    }
                    skinningIndices.insert(static_cast<uint16_t>(v.i1));
                    skinningIndices.insert(static_cast<uint16_t>(v.i2));
                    skinningIndices.insert(static_cast<uint16_t>(v.i3));
                    skinningIndices.insert(static_cast<uint16_t>(v.i4));

                    maxSkinningIndice = std::max({
                        maxSkinningIndice,
                        static_cast<uint16_t>(v.i1),
                        static_cast<uint16_t>(v.i2),
                        static_cast<uint16_t>(v.i3),
                        static_cast<uint16_t>(v.i4)
                    });

                    // Веса
                    const unsigned char* currentWeightPtr = weightDataPtr + (i * weightStride);
                    if (weightComponentType == TINYGLTF_COMPONENT_TYPE_FLOAT) {
                        const float* buf = reinterpret_cast<const float*>(currentWeightPtr);
                        v.w1 = buf[0]; v.w2 = buf[1]; v.w3 = buf[2]; v.w4 = buf[3];
                    } 
                    else if (weightComponentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE) {
                        const uint8_t* buf = reinterpret_cast<const uint8_t*>(currentWeightPtr);
                        float scale = weightNormalized ? 1.0f / 255.0f : 1.0f;
                        v.w1 = static_cast<float>(buf[0]) * scale;
                        v.w2 = static_cast<float>(buf[1]) * scale;
                        v.w3 = static_cast<float>(buf[2]) * scale;
                        v.w4 = static_cast<float>(buf[3]) * scale;
                    } 
                    else if (weightComponentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                        const uint16_t* buf = reinterpret_cast<const uint16_t*>(currentWeightPtr);
                        float scale = weightNormalized ? 1.0f / 65535.0f : 1.0f;
                        v.w1 = static_cast<float>(buf[0]) * scale;
                        v.w2 = static_cast<float>(buf[1]) * scale;
                        v.w3 = static_cast<float>(buf[2]) * scale;
                        v.w4 = static_cast<float>(buf[3]) * scale;
                    } 
                    else if (weightComponentType == TINYGLTF_COMPONENT_TYPE_SHORT) {
                        const int16_t* buf = reinterpret_cast<const int16_t*>(currentWeightPtr);
                        float scale = weightNormalized ? 1.0f / 32767.0f : 1.0f;
                        v.w1 = static_cast<float>(buf[0]) * scale;
                        v.w2 = static_cast<float>(buf[1]) * scale;
                        v.w3 = static_cast<float>(buf[2]) * scale;
                        v.w4 = static_cast<float>(buf[3]) * scale;
                    }
                } else {
                    // Скиннинг отсутствует
                    // Останется мусор, но программа впринципе всеравно не будет это использовать
                }

                vertices.push_back(v);
            }


            // Индексы (оставляем без изменений)
            std::vector<uint32_t> indices32 = getAccessorIndices(model, primitive.indices);
            if (indices32.empty()) continue;

            bool need32bit = false;
            for (uint32_t idx : indices32) {
                if (idx > 65535) { need32bit = true; break; }
            }

            Mesh newMesh;

            if (need32bit) {
                newMesh = Mesh::create(vertices, indices32);
            } else {
                std::vector<uint16_t> indices16;
                indices16.reserve(indices32.size());
                for (uint32_t idx : indices32)
                    indices16.push_back(static_cast<uint16_t>(idx));
                newMesh = Mesh::create(vertices, indices16);
            }

            newMesh.hasSkinning = hasSkinning && (nodeSkinIndex >= 0);
            newMesh.skinIndex = newMesh.hasSkinning ? nodeSkinIndex : -1;

            // === Morph targets ===
            newMesh.hasMorphs  = false;
            newMesh.morphCount = 0;

            if (!primitive.targets.empty()) {
                std::vector<std::vector<float>> morphPosDeltas;
                std::vector<std::vector<float>> morphNrmDeltas;
                morphPosDeltas.reserve(primitive.targets.size());
                morphNrmDeltas.reserve(primitive.targets.size());

                for (const auto& tgt : primitive.targets) {
                    auto pIt = tgt.find("POSITION");
                    morphPosDeltas.push_back(
                        pIt != tgt.end()
                            ? getMorphAccessorFloats(model, pIt->second, vertexCount)
                            : std::vector<float>(vertexCount * 3, 0.0f));

                    auto nIt = tgt.find("NORMAL");
                    morphNrmDeltas.push_back(
                        nIt != tgt.end()
                            ? getMorphAccessorFloats(model, nIt->second, vertexCount)
                            : std::vector<float>(vertexCount * 3, 0.0f));
                }

                bgfx::TextureHandle posTex = createMorphTexture(morphPosDeltas, vertexCount);
                bgfx::TextureHandle nrmTex = createMorphTexture(morphNrmDeltas, vertexCount);

                if (bgfx::isValid(posTex) && bgfx::isValid(nrmTex)) {
                    newMesh.morphPosTex = posTex;
                    newMesh.morphNrmTex = nrmTex;
                    newMesh.hasMorphs   = true;
                    newMesh.morphCount  = static_cast<uint16_t>(primitive.targets.size());
                } else {
                    // Не оставляем висячих handle'ов — иначе destroy() их не увидит.
                    if (bgfx::isValid(posTex)) bgfx::destroy(posTex);
                    if (bgfx::isValid(nrmTex)) bgfx::destroy(nrmTex);
                }
            }

            if (hasSkinning &&
                nodeSkinIndex >= 0 &&
                nodeSkinIndex < static_cast<int>(parent->skeletons.size()))
            {
                newMesh.numBones = static_cast<uint16_t>(parent->skeletons[nodeSkinIndex].bones.size());
            } else {
                newMesh.numBones = 0;
            }
        
            newMesh.globalTransform = globalTransform;
            newMesh.invGlobalTransform = glm::inverse(globalTransform);
            newMesh.maxSkinningIndice = maxSkinningIndice;
            newMesh.skinningIndices = std::move(skinningIndices);

            newMesh.importedModelParent = parent;

            // Текстура
            if (primitive.material >= 0 && primitive.material < static_cast<int>(model.materials.size())) {
                const auto& mat = model.materials[primitive.material];
                int baseColorTexIdx = mat.pbrMetallicRoughness.baseColorTexture.index;
                if (baseColorTexIdx >= 0) {
                    auto it = texturesByIndex.find(baseColorTexIdx);
                    /*if (it != texturesByIndex.end()) {
                        newMesh.texture = it->second;
                    } 
                    else {
                        newMesh.texture = loadTexture(model, baseColorTexIdx, enableSRGBMode);
                        texturesByIndex[baseColorTexIdx] = newMesh.texture;
                    }*/
                    newMesh.mipmaps = new TextureMipmaps();
                    newMesh.texture = loadTexture(model, baseColorTexIdx, enableSRGBMode, newMesh.mipmaps);
                }

                // Карта нормалей и материала
                int normalTexIndex = mat.normalTexture.index;
                int metallicRoughnessTexIndex = mat.pbrMetallicRoughness.metallicRoughnessTexture.index;

                if (normalTexIndex >= 0) {
                    auto it = texturesByIndex.find(normalTexIndex);
                    /*if (it != texturesByIndex.end()) {
                        newMesh.normalMap = it->second;
                    } 
                    else {
                        newMesh.normalMap = loadTexture(model, normalTexIndex, false);
                        texturesByIndex[normalTexIndex] = newMesh.normalMap;
                    }*/
                   newMesh.normalMap = loadTexture(model, normalTexIndex, false);
                }
                if (metallicRoughnessTexIndex >= 0) {
                    auto it = texturesByIndex.find(metallicRoughnessTexIndex);
                    /*if (it != texturesByIndex.end()) {
                        newMesh.materialMap = it->second;
                    } 
                    else {
                        newMesh.materialMap = loadTexture(model, metallicRoughnessTexIndex, false);
                        texturesByIndex[metallicRoughnessTexIndex] = newMesh.materialMap;
                    }*/
                    texturesByIndex[metallicRoughnessTexIndex] = newMesh.materialMap;
                }


                // Самосвечение
                int emissiveTexIndex = mat.emissiveTexture.index;
                newMesh.emissiveFactor[0] = mat.emissiveFactor[0];
                newMesh.emissiveFactor[1] = mat.emissiveFactor[1];
                newMesh.emissiveFactor[2] = mat.emissiveFactor[2];

                if (emissiveTexIndex >= 0) {
                    auto it = texturesByIndex.find(emissiveTexIndex);
                    /*if (it != texturesByIndex.end()) {
                        newMesh.emissiveMap = it->second;
                    } 
                    else {
                        newMesh.emissiveMap = loadTexture(model, emissiveTexIndex, enableSRGBMode);
                        texturesByIndex[emissiveTexIndex] = newMesh.emissiveMap;
                    }*/
                    newMesh.emissiveMap = loadTexture(model, emissiveTexIndex, enableSRGBMode);
                }
            }

            loadedMeshes.push_back(std::move(newMesh));
        }
    }

    // Рекурсивно идем в дочерние ноды, передавая текущую матрицу как родительскую
    for (int childIdx : node.children) {
        processNode(model, childIdx, globalTransform, loadedMeshes, parent);
    }
}



ImportedToMipuWorldModel* ImportGLTF(tinygltf::Model& model) {
    ImportedToMipuWorldModel* result = new ImportedToMipuWorldModel();

    result->skeletons.reserve(model.skins.size());
    for (const auto& skin : model.skins) {
        result->skeletons.push_back(buildSkeleton(model, skin));
    }

    int sceneIdx = model.defaultScene >= 0 ? model.defaultScene : 0;
    if (sceneIdx < static_cast<int>(model.scenes.size())) {
        const auto& scene = model.scenes[sceneIdx];
        
        for (int rootNodeIdx : scene.nodes) {
            processNode(model, rootNodeIdx, glm::mat4(1.0f), result->meshes, result);
        }
    }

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
        return {};
    }

    std::vector<Mesh> loadedMeshes;

    // В glTF может быть несколько сцен, берем дефолтную или нулевую
    int sceneIdx = model.defaultScene >= 0 ? model.defaultScene : 0;
    if (sceneIdx < static_cast<int>(model.scenes.size())) {
        const auto& scene = model.scenes[sceneIdx];
        
        // Запускаем рекурсивный обход от корня сцены с единичной матрицей
        for (int rootNodeIdx : scene.nodes) {
            processNode(model, rootNodeIdx, glm::mat4(1.0f), loadedMeshes);
        }
    }

    return loadedMeshes;
}*/