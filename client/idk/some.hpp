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

#include "../../engine/tinygltf.hpp"

#include "values.hpp"
extern bgfx::UniformHandle u_MeshGlobalTransform;
extern bgfx::UniformHandle u_MeshParams;
extern bgfx::UniformHandle u_MeshSkinningParams;
extern bgfx::UniformHandle s_MeshTexture;
extern bgfx::UniformHandle s_MeshMaterialMap;
extern bgfx::UniformHandle s_MeshNormalMap;
extern bgfx::UniformHandle s_MeshEmissiveMap;
extern bgfx::UniformHandle u_MeshEmissiveFactor;

// Старое название структуры
// Надо потом перемеиновать
// PosNormalUVIndicesWeightVertex
struct PosColorVertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v;

    float i1, i2, i3, i4;
    // Индексы костей (скиннинг)
    // Вроде бы должно хватать, но на случай можно больше
    float w1, w2, w3, w4;
    // Веса (скиннинг)

    
    static void init() {
        ms_layout
            .begin()
            .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::Normal,    3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
            // Проблема
            // Vulkan спокойно впитывает любые данные
            // А вот DirectX, который по-умолчанию для Windows, не хочет
            // Поэтому воли здесь меньше
            .add(bgfx::Attrib::Indices,   4, bgfx::AttribType::Float) 
            .add(bgfx::Attrib::Weight, 4, bgfx::AttribType::Float)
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
    bgfx::TextureHandle texture = BGFX_INVALID_HANDLE;     // альбедо, или просто текстура
    bgfx::TextureHandle materialMap = BGFX_INVALID_HANDLE; // текстура материала формата metallic-roughness
    bgfx::TextureHandle normalMap = BGFX_INVALID_HANDLE;   // карта нормалей
    bgfx::TextureHandle emissiveMap = BGFX_INVALID_HANDLE; // карта самосвечения/излучения
    float emissiveFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};    // фактор самоизлучения. Я не знаю, используется ли четвертый канал, но bgfx в юниформах обычно принимает тоьлко vec4 или sampler

    bool hasSkinning = false;
    glm::mat4 globalTransform = glm::mat4(1.0f);
    std::unordered_set<uint16_t> skinningIndices;
    uint16_t maxSkinningIndice;
    int skinIndex = -1;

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


    void set(bool setUniforms = true, bool rigged = true) const {
        bgfx::setVertexBuffer(0, vert);
        bgfx::setIndexBuffer(indx);

        if (setUniforms) {
            // На всякий случай автоматически буду устанавливать матрицу
            // Но для геометрических примитивов он не нужен(ну или трансформация просто будет нулевой, не критично)
            // а в примитивных шейдерах юниформа глобальной трансформацции более не используется
            bgfx::setUniform(u_MeshGlobalTransform, glm::value_ptr(globalTransform));

            float meshData[4] = {
                bgfx::isValid(texture) ? 1.0f : 0.0f,
                bgfx::isValid(materialMap) ? 1.0f : 0.0f, 
                bgfx::isValid(normalMap) ? 1.0f : 0.0f,
                (bgfx::isValid(emissiveMap) || (emissiveFactor[0] > 0.0f || emissiveFactor[1] > 0.0f || emissiveFactor[2] > 0.0f || emissiveFactor[3] > 0.0f)) ? 1.0f : 0.0f,
            };
          
            float meshSkinningData[4] = { // mpclient.exe caused an Access Violation at location 00007FFE2F85155E in module aticfx64.dll Reading from location 000001A2E76853D0.
                rigged && hasSkinning ? 1.0f : 0.0f,
                rigged && hasSkinning ? static_cast<float>(maxSkinningIndice) : 0.0f,
                0.0f, 0.0f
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



// Всякая вспомогательная структура
// Скиннинг
/*struct SkinningVertex {
    unsigned int joints[4]; // ID костей
    float weights[4];       // Веса костей
}; не используется*/

namespace Skinning {
struct Bone {
    std::string name;        // Имя узла (для отладки/анимаций)
    int nodeIndex = -1;      // Индекс ноды в model.nodes
    int jointIndex = -1;     // Индекс кости в skin.joints (0..N-1)
    int parentJointIndex = -1; // Индекс родителя ВНУТРИ массива skin.joints (-1 если корень)

    // Локальная трансформация (TRS)
    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f}; // (w, x, y, z)
    glm::vec3 scale{1.0f};

    glm::mat4 invBindMatrix{1.0f}; // Inverse Bind Matrix из аксессора

    // Матрицы, вычисляемые каждый кадр / при обновлении позы
    glm::mat4 localTransform{1.0f};
    glm::mat4 globalTransform{1.0f};
};

struct Skeleton {
    std::vector<Bone> bones;
    std::map<int, int> nodeToJoint; // nodeIndex -> jointIndex

    // 1. Обновление позы скелета (Forward Kinematics)
    void updateTransforms() {
        for (size_t i = 0; i < bones.size(); ++i) {
            Bone& bone = bones[i];

            // Вычисляем локальную матрицу T * R * S
            glm::mat4 T = glm::translate(glm::mat4(1.0f), bone.translation);
            glm::mat4 R = glm::mat4_cast(bone.rotation);
            glm::mat4 S = glm::scale(glm::mat4(1.0f), bone.scale);
            
            bone.localTransform = T * R * S;

            // Расчет глобальной матрицы относительно родителя
            if (bone.parentJointIndex >= 0) {
                bone.globalTransform = bones[bone.parentJointIndex].globalTransform * bone.localTransform;
            } else {
                bone.globalTransform = bone.localTransform;
            }
        }
    }

    // 2. Генерация палитры матриц для шейдера (GPU Skinning)
    // meshGlobalTransform — глобальная матрица узла, в котором находится меш
    std::vector<glm::mat4> getFinalSkinningMatrices(const glm::mat4& meshGlobalTransform) const {
        std::vector<glm::mat4> finalMatrices(bones.size());
        glm::mat4 invMeshTransform = glm::inverse(meshGlobalTransform);

        for (size_t i = 0; i < bones.size(); ++i) {
            // Формула: MeshLocalSpace -> JointBindSpace -> JointWorldSpace -> MeshLocalSpace
            finalMatrices[i] = invMeshTransform * bones[i].globalTransform * bones[i].invBindMatrix;
        }

        return finalMatrices;
    }
};

    void updateTransforms(const tinygltf::Model& model, const glm::mat4& meshGlobalTransform) {
        // 1. Сначала обновляем глобальные матрицы для всех нод сцены/скелета
        // (учитывая иерархию костей: parentJointIndex)
        std::vector<glm::mat4> globalTransforms(bones.size());

        for (size_t i = 0; i < bones.size(); ++i) {
            Bone& bone = bones[i];

            // Локальная TRS-матрица кости (или от анимации, или дефолтная)
            glm::mat4 localTRS = glm::translate(glm::mat4(1.0f), bone.translation) *
                                 glm::mat2_cast(bone.rotation) *
                                 glm::scale(glm::mat4(1.0f), bone.scale);

            if (bone.parentJointIndex >= 0) {
                // Глобальная = Глобальная родителя * Локальная текущей
                globalTransforms[i] = globalTransforms[bone.parentJointIndex] * localTRS;
            } else {
                // Корень скелета
                globalTransforms[i] = localTRS;
            }
        }

        // 2. Расчет финальных матриц для передачи в GPU шейдер
        glm::mat4 invMeshTransform = glm::inverse(meshGlobalTransform);
        skinningPalette.resize(bones.size());

        for (size_t i = 0; i < bones.size(); ++i) {
            skinningPalette[i] = invMeshTransform * globalTransforms[i] * bones[i].invBindMatrix;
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
        bone.parentJointIndex = -1;
        int currParentNode = nodeParents.count(nodeIdx) ? nodeParents[nodeIdx] : -1;
        while (currParentNode != -1) {
            if (skeleton.nodeToJoint.count(currParentNode)) {
                bone.parentJointIndex = skeleton.nodeToJoint[currParentNode];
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

    // Первичный расчет глобальных матриц для позы по умолчанию
    skeleton.updateTransforms();

    return skeleton;
}

static bgfx::TextureHandle loadTexture(const tinygltf::Model& model, int textureIndex, bool sRGBMode = false) {
    if (textureIndex < 0 || textureIndex >= static_cast<int>(model.textures.size()))
        return BGFX_INVALID_HANDLE;

    const auto& tex = model.textures[textureIndex];
    if (tex.source < 0 || tex.source >= static_cast<int>(model.images.size()))
        return BGFX_INVALID_HANDLE;

    const auto& image = model.images[tex.source];
    if (!image.image.empty()) {
        bgfx::TextureFormat::Enum fmt = (image.component == 4) ? 
            bgfx::TextureFormat::RGBA8 : bgfx::TextureFormat::RGB8;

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

            if (sRGBMode) flags |= BGFX_TEXTURE_SRGB;
        }

        return bgfx::createTexture2D(
            image.width, image.height, false, 1, fmt,
            flags,
            bgfx::copy(image.image.data(), image.image.size())
        );
    }
    return BGFX_INVALID_HANDLE;
}


// Рекурсивная функция обхода дерева нод
static void processNode(
    const tinygltf::Model& model,
    int nodeIdx,
    const glm::mat4& parentTransform,
    std::vector<Mesh>& loadedMeshes) 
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

                /*if (!hasSkinning) {
                    glm::vec4 worldPos = globalTransform * glm::vec4(positions[3*i + 0], positions[3*i + 1], positions[3*i + 2], 1.0f);
                    v.x = worldPos.x; v.y = worldPos.y; v.z = worldPos.z;

                    glm::vec3 localNormal(normals[3*i + 0], normals[3*i + 1], normals[3*i + 2]);
                    if (glm::length(localNormal) > 0.0001f) {
                        glm::vec3 worldNormal = glm::normalize(normalMatrix * localNormal);
                        v.nx = worldNormal.x; v.ny = worldNormal.y; v.nz = worldNormal.z;
                    } else {
                        v.nx = 0.0f; v.ny = 0.0f; v.nz = 0.0f;
                    }
                } else {
                    // Проблема: Скинниинг требует только локальных координат
                    v.x = positions[3*i + 0];
                    v.y = positions[3*i + 1];
                    v.z = positions[3*i + 2];

                    v.nx = normals[3*i + 0];
                    v.ny = normals[3*i + 1];
                    v.nz = normals[3*i + 2];
                }*/

                // Я попробую дать эту задачу не CPU, а GPU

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
        
            newMesh.globalTransform = globalTransform;
            newMesh.maxSkinningIndice = maxSkinningIndice;
            newMesh.skinningIndices = std::move(skinningIndices);

            // Текстура
            if (primitive.material >= 0 && primitive.material < static_cast<int>(model.materials.size())) {
                const auto& mat = model.materials[primitive.material];
                int baseColorTexIdx = mat.pbrMetallicRoughness.baseColorTexture.index;
                if (baseColorTexIdx >= 0) {
                    auto it = texturesByIndex.find(baseColorTexIdx);
                    if (it != texturesByIndex.end()) {
                        newMesh.texture = it->second;
                    } 
                    else {
                        newMesh.texture = loadTexture(model, baseColorTexIdx, enableSRGBMode);
                        texturesByIndex[baseColorTexIdx] = newMesh.texture;
                    }
                }

                // Карта нормалей и материала
                int normalTexIndex = mat.normalTexture.index;
                int metallicRoughnessTexIndex = mat.pbrMetallicRoughness.metallicRoughnessTexture.index;

                if (normalTexIndex >= 0) {
                    auto it = texturesByIndex.find(normalTexIndex);
                    if (it != texturesByIndex.end()) {
                        newMesh.normalMap = it->second;
                    } 
                    else {
                        newMesh.normalMap = loadTexture(model, normalTexIndex, false);
                        texturesByIndex[normalTexIndex] = newMesh.normalMap;
                    }
                }
                if (metallicRoughnessTexIndex >= 0) {
                    auto it = texturesByIndex.find(metallicRoughnessTexIndex);
                    if (it != texturesByIndex.end()) {
                        newMesh.materialMap = it->second;
                    } 
                    else {
                        newMesh.materialMap = loadTexture(model, metallicRoughnessTexIndex, false);
                        texturesByIndex[metallicRoughnessTexIndex] = newMesh.materialMap;
                    }
                }


                // Самосвечение
                int emissiveTexIndex = mat.emissiveTexture.index;
                newMesh.emissiveFactor[0] = mat.emissiveFactor[0];
                newMesh.emissiveFactor[1] = mat.emissiveFactor[1];
                newMesh.emissiveFactor[2] = mat.emissiveFactor[2];

                if (emissiveTexIndex >= 0) {
                    auto it = texturesByIndex.find(emissiveTexIndex);
                    if (it != texturesByIndex.end()) {
                        newMesh.emissiveMap = it->second;
                    } 
                    else {
                        newMesh.emissiveMap = loadTexture(model, emissiveTexIndex, enableSRGBMode);
                        texturesByIndex[emissiveTexIndex] = newMesh.emissiveMap;
                    }
                }
            }

            loadedMeshes.push_back(std::move(newMesh));
        }
    }

    // Рекурсивно идем в дочерние ноды, передавая текущую матрицу как родительскую
    for (int childIdx : node.children) {
        processNode(model, childIdx, globalTransform, loadedMeshes);
    }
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
}