#pragma once


#include <bgfx/bgfx.h>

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


struct PosColTexCoordVertex {
    float x,y,z;
    uint8_t r,g,b,a;
    float u,v;
    static void init() {
        ms_layout
            .begin()
            .add(bgfx::Attrib::Position,  3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,    4, bgfx::AttribType::Uint8, true)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
            .end();
    }
    static bgfx::VertexLayout ms_layout;
};
bgfx::VertexLayout PosColTexCoordVertex::ms_layout;

bgfx::VertexBufferHandle s_quadVB = BGFX_INVALID_HANDLE;
bgfx::IndexBufferHandle s_quadIB = BGFX_INVALID_HANDLE;