#pragma once

#include <bgfx/bgfx.h>
#include <vector>
#include <cmath>
#include <cstdint>

struct PosColorVertex {
    float x, y, z;
    float nx, ny, nz;
    uint32_t abgr;
    
    static void init() {
        ms_layout
            .begin()
            .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::Normal,    3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,   4, bgfx::AttribType::Uint8, true)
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

    void draw(bgfx::ViewId viewId) const {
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
        {-1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0xff000000}, // 0
        { 1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0xff0000ff}, // 1
        {-1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0xff00ff00}, // 2
        { 1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0xff00ffff}, // 3

        // Задняя грань (Нормаль Z-)
        { 1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0xffff00ff}, // 4
        {-1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0xffff0000}, // 5
        { 1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0xffffffff}, // 6
        {-1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0xffffff00}, // 7

        // Верхняя грань (Нормаль Y+)
        {-1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0xffff0000}, // 8
        { 1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0xffff00ff}, // 9
        {-1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0xff000000}, // 10
        { 1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0xff0000ff}, // 11

        // Нижняя грань (Нормаль Y-)
        {-1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0xff00ff00}, // 12
        { 1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0xff00ffff}, // 13
        {-1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0xffffff00}, // 14
        { 1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0xffffffff}, // 15

        // Правая грань (Нормаль X+)
        { 1.0f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0xff0000ff}, // 16
        { 1.0f,  1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0xffff00ff}, // 17
        { 1.0f, -1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0xff00ffff}, // 18
        { 1.0f, -1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0xffffffff}, // 19

        // Левая грань (Нормаль X-)
        {-1.0f,  1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0xffff0000}, // 20
        {-1.0f,  1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0xff000000}, // 21
        {-1.0f, -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0xffffff00}, // 22
        {-1.0f, -1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0xff00ff00}  // 23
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
            
            sphereVerts.push_back({x, y, z, x, y, z, 0xffffffff});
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
        cylVerts.push_back({x,  halfH, z, x, 0.0f, z, 0xffffffff}); // Верх боковины
        cylVerts.push_back({x, -halfH, z, x, 0.0f, z, 0xffffffff}); // Ниж боковины
    }
    for (int i = 0; i < cylSegments; ++i) {
        int start = i * 2;
        cylIndices.push_back(start); cylIndices.push_back(start + 1); cylIndices.push_back(start + 2);
        cylIndices.push_back(start + 1); cylIndices.push_back(start + 3); cylIndices.push_back(start + 2);
    }

    // 2.2 Верхняя плоская крышка (Нормали строго вверх Y+)
    int topCapStartIdx = cylVerts.size();
    cylVerts.push_back({0.0f, halfH, 0.0f, 0.0f, 1.0f, 0.0f, 0xffffffff}); // Центр верха
    for (int i = 0; i <= cylSegments; ++i) {
        float angle = 2.0f * PI * i / cylSegments;
        cylVerts.push_back({cosf(angle), halfH, sinf(angle), 0.0f, 1.0f, 0.0f, 0xffffffff});
    }
    for (int i = 1; i <= cylSegments; ++i) {
        cylIndices.push_back(topCapStartIdx);
        cylIndices.push_back(topCapStartIdx + i);
        cylIndices.push_back(topCapStartIdx + i + 1);
    }

    // 2.3 Нижняя плоская крышка (Нормали строго вниз Y-)
    int bottomCapStartIdx = cylVerts.size();
    cylVerts.push_back({0.0f, -halfH, 0.0f, 0.0f, -1.0f, 0.0f, 0xffffffff}); // Центр низа
    for (int i = 0; i <= cylSegments; ++i) {
        float angle = 2.0f * PI * i / cylSegments;
        cylVerts.push_back({cosf(angle), -halfH, sinf(angle), 0.0f, -1.0f, 0.0f, 0xffffffff});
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
            
            capVerts.push_back({x, y, z, nx, ny, nz, 0xffffffff});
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
    coneVerts.push_back({0.0f, coneHeight * 0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 0xffffffff}); 
    
    for (int i = 0; i <= coneSegments; ++i) {
        float angle = 2.0f * PI * i / coneSegments;
        float c = cosf(angle);
        float s = sinf(angle);
        
        float nx = c * n_radial;
        float nz = s * n_radial;
        coneVerts.push_back({c * coneRadius, -coneHeight * 0.5f, s * coneRadius, nx, ny_side, nz, 0xffffffff});
    }
    for (int i = 1; i <= coneSegments; ++i) {
        coneIndices.push_back(sideTipIdx);
        coneIndices.push_back(sideTipIdx + i);
        coneIndices.push_back(sideTipIdx + i + 1);
    }
    int baseCenterIdx = coneVerts.size();
    coneVerts.push_back({0.0f, -coneHeight * 0.5f, 0.0f, 0.0f, -1.0f, 0.0f, 0xffffffff});
    for (int i = 0; i <= coneSegments; ++i) {
        float angle = 2.0f * PI * i / coneSegments;
        coneVerts.push_back({cosf(angle) * coneRadius, -coneHeight * 0.5f, sinf(angle) * coneRadius, 0.0f, -1.0f, 0.0f, 0xffffffff});
    }
    for (int i = 1; i <= coneSegments; ++i) {
        coneIndices.push_back(baseCenterIdx);
        coneIndices.push_back(baseCenterIdx + i + 1);
        coneIndices.push_back(baseCenterIdx + i);
    }
    result.push_back(Mesh::create(coneVerts, coneIndices));

    return result;
}