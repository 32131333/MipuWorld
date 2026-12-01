#pragma once

extern bgfx::ViewId globalViewId;
extern uint8_t usingViewsForRendering;

struct TextureMipmaps {
    // На базовом размере: 1024
    bgfx::TextureHandle x2  = BGFX_INVALID_HANDLE; // 512
    bgfx::TextureHandle x4  = BGFX_INVALID_HANDLE; // 256
    bgfx::TextureHandle x8  = BGFX_INVALID_HANDLE; // 128
    bgfx::TextureHandle x16 = BGFX_INVALID_HANDLE; // 64

    bool generate(bgfx::TextureHandle tid, uint16_t realWidth, uint16_t realHeight) {
        // Если невожможно сгенерировать мипмапы, пусть будут сгенерированы в последующем кадре
        if (globalViewId+4>(256-usingViewsForRendering)) return false;


        bgfx::TextureFormat::Enum fmt = bgfx::TextureFormat::RGBA8;
        uint64_t flags = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_TEXTURE_RT;

        // Ввожу макрос
        // Если нулевой размер?
        #define DefineTexture(X) \
            uint16_t widthX##X = std::max<uint16_t>(1, realWidth/X); \
            uint16_t heightX##X = std::max<uint16_t>(1, realHeight/X); \
            x##X = bgfx::createTexture2D(widthX##X, heightX##X, false, 1, fmt, flags)

        DefineTexture(2);
        DefineTexture(4);
        DefineTexture(8);
        DefineTexture(16);


        // Генерация содержимой текстуры
        // т.к. у меня есть шейдер downSample, я попробую сгенерировать на GPU

        auto state = BGFX_STATE_WRITE_RGB
            | BGFX_STATE_WRITE_A;


        #define ProcessTexture(X, takeFrom, width, height) \
            bgfx::FrameBufferHandle frameX##X = bgfx::createFrameBuffer(1, &x##X, false); \
            bgfx::setViewFrameBuffer(globalViewId, frameX##X); \
            bgfx::setViewRect(globalViewId, 0, 0, widthX##X, heightX##X); \
            bgfx::setTexture(0, s_gBufferAlbedo, takeFrom); \
            bgfx::setState(state); \
            \
            float pixSizeDataX##X[4] = { \
                1.0f/static_cast<float>(width), 1.0f/static_cast<float>(height), \
                0.0f, 0.0f \
            }; \
            bgfx::setUniform(u_pixelSize, pixSizeDataX##X); \
            \
            bgfx::setVertexBuffer(0, s_quadVB); \
            bgfx::setIndexBuffer(s_quadIB); \
            bgfx::submit(globalViewId, downSampleProgram); \
            bgfx::destroy(frameX##X); \
            globalViewId++
        
        ProcessTexture(2, tid, realWidth, realHeight);
        ProcessTexture(4,  x2, widthX2,   heightX2);
        ProcessTexture(8,  x4, widthX4,   heightX4);
        ProcessTexture(16, x8, widthX8,   heightX8);

        #undef DefineTexture
        #undef ProcessTexture

        return true;
    }

    ~TextureMipmaps() {
        // Важно, если структура будет переносимой или чтото в таком духе, где он будет храниться явно не так, 
        // надо убрать декструктор
        #define D(X) if (bgfx::isValid(x##X)) bgfx::destroy(x##X);

        D(2);D(4);D(8);D(16);

        #undef D
    }
};