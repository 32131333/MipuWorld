#pragma once

#include "TaskQueue.hpp"

#include "shaderloader.hpp"
#include "Vertices.hpp"

#include <cmath>

extern bgfx::ViewId globalViewId;
extern const uint8_t usingViewsForRendering;

extern bgfx::VertexBufferHandle s_quadVB;
extern bgfx::IndexBufferHandle s_quadIB;

struct TextureMipmaps {
    /*
    // Пример: На базовом размере: 1024
    bgfx::TextureHandle x2  = BGFX_INVALID_HANDLE; // 512
    bgfx::TextureHandle x4  = BGFX_INVALID_HANDLE; // 256
    bgfx::TextureHandle x8  = BGFX_INVALID_HANDLE; // 128
    bgfx::TextureHandle x16 = BGFX_INVALID_HANDLE; // 64

    // После созданиямипмапов GPU начала моментально без причины падать
    // Связано ли это с мгновенным уничтожением frameX##X?
    // Если это так, мне придётся уничтожать его только после уничтожения самой текстуры
    bgfx::FrameBufferHandle frameX2 = BGFX_INVALID_HANDLE;
    bgfx::FrameBufferHandle frameX4 = BGFX_INVALID_HANDLE;
    bgfx::FrameBufferHandle frameX8 = BGFX_INVALID_HANDLE;
    bgfx::FrameBufferHandle frameX16 = BGFX_INVALID_HANDLE;

    bool ready = false;

    uint16_t width;
    uint16_t height;

    
    bool generate(bgfx::TextureHandle tid, uint16_t realWidth, uint16_t realHeight, bool useExternFlags = false, uint64_t externFlags = 0) {
        if (ready) return true;

        // Если невожможно сгенерировать мипмапы, пусть будут сгенерированы в последующем кадре
        if (globalViewId+4>(256-usingViewsForRendering)) return false;

        width = realWidth;
        height = realHeight;

        bgfx::TextureFormat::Enum fmt = bgfx::TextureFormat::RGBA8;
        uint64_t flags = (useExternFlags ? externFlags : (BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP)) | BGFX_TEXTURE_RT;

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


        #define ProcessTexture(X, takeFrom, _width, _height) \
            frameX##X = bgfx::createFrameBuffer(1, &x##X, false); \
            bgfx::setViewFrameBuffer(globalViewId, frameX##X); \
            bgfx::setViewRect(globalViewId, 0, 0, widthX##X, heightX##X); \
            bgfx::setTexture(0, s_gBufferAlbedo, takeFrom); \
            bgfx::setState(state); \
            \
            float pixSizeDataX##X[4] = { \
                1.0f/static_cast<float>(_width), 1.0f/static_cast<float>(_height), \
                0.0f, 0.0f \
            }; \
            bgfx::setUniform(u_pixelSize, pixSizeDataX##X); \
            \
            bgfx::setVertexBuffer(0, s_quadVB); \
            bgfx::setIndexBuffer(s_quadIB); \
            bgfx::submit(globalViewId, downSampleProgram); \
            globalViewId++
        
        ProcessTexture(2, tid, realWidth, realHeight);
        ProcessTexture(4,  x2, widthX2,   heightX2);
        ProcessTexture(8,  x4, widthX4,   heightX4);
        ProcessTexture(16, x8, widthX8,   heightX8);

        #undef DefineTexture
        #undef ProcessTexture

        ready = true;
        return true;
    }*/

    // Я скормил этот код ИИ.
    // Первый мне говорит, что лучше через CPU
    // Второй говорит както не так
    // Я попробую сделать какта чтото так

    struct data {
        bgfx::FrameBufferHandle fb;
        bgfx::Attachment* a;
    };
    std::vector<data> b;
    bool initialised = false;
    bool ready = false;
    uint16_t width;
    uint16_t height;

    bool generate(bgfx::TextureHandle tid, uint16_t realWidth, uint16_t realHeight) {
        if (ready) return true;

        auto state = BGFX_STATE_WRITE_RGB
            | BGFX_STATE_WRITE_A;

        const uint16_t base = 2U;
        uint16_t maxLevel = std::max<uint16_t>(
            std::log2(std::max(realWidth, realHeight)) / std::log2(base),
            1U
        );

        if (!initialised) {
            for (uint16_t i = 1U; i < (maxLevel+1); i++) {
                data dat;
                dat.a = new bgfx::Attachment();
                dat.a->init(
                    tid,
                    bgfx::Access::Write,
                    0,
                    1,
                    i
                );

                dat.fb = bgfx::createFrameBuffer(1, dat.a, false);
                b.push_back(std::move(dat));
            }
            initialised = true;
        }

        auto requiredViews = b.size();
        if (globalViewId+requiredViews>(256-usingViewsForRendering)) return false;
        
        for (uint16_t i = 0U; i < requiredViews; i++) {
            auto mip = i+1;
            
            uint16_t srcW = std::max(realWidth  >> i, 1);
            uint16_t srcH = std::max(realHeight >> i, 1);
            uint16_t dstW = std::max(realWidth  >> (i + 1), 1);
            uint16_t dstH = std::max(realHeight >> (i + 1), 1);

            bgfx::setViewFrameBuffer(globalViewId, b[mip].fb);
            bgfx::setViewRect(globalViewId, 0, 0, dstW, dstH);

            bgfx::setTexture(
                0,
                s_gBufferAlbedo,
                tid,
                0, 1,
                i, 1
            ); // <- Существует ли вообще в моей установленной версии эта перегрузка?
            // Я обновил bgfx и, кажись, понял, что это новая перегрузка, появившаяся в 2026

            float pixelSize[4] = {
                1.0f / srcW, 1.0f / srcH, 0.0f, 0.0f
            };
            bgfx::setUniform(u_pixelSize, pixelSize);

            bgfx::setState(state);

            bgfx::setVertexBuffer(0, s_quadVB);
            bgfx::setIndexBuffer(s_quadIB);

            bgfx::submit(globalViewId, downSampleProgram);

            globalViewId++;
        }

        ready = true;
        return true;
    }

    void readyUniforms(uint16_t startingFrom=0) {
        /*bgfx::setTexture(startingFrom,   s_MipmapX2,  x2);
        bgfx::setTexture(startingFrom+1, s_MipmapX4,  x4);
        bgfx::setTexture(startingFrom+2, s_MipmapX8,  x8);
        bgfx::setTexture(startingFrom+3, s_MipmapX16, x16);*/

        float sizeData[4] = {
            1.0f/static_cast<float>(width), 1.0f/static_cast<float>(height),
            static_cast<float>(width), static_cast<float>(height)
        };
        bgfx::setUniform(u_pixelSize, sizeData);
    }



    // ОТЛОЖЕННАЯ ЧАСТЬ
    struct txtmpstskentity {
        TextureMipmaps* ptr;
        bgfx::TextureHandle tid;
        uint16_t realWidth;
        uint16_t realHeight;
    };
    txtmpstskentity* rl = nullptr;
    static bool defer_call(void* ptr) {
        auto a = static_cast<txtmpstskentity*>(ptr);

        bool removed = false;

        if (a->ptr == nullptr) {
            removed = true; 
        } else {
            removed = a->ptr->generate(a->tid, a->realWidth, a->realHeight);
        }

        
        if (removed) { 
            if (a->ptr != nullptr) a->ptr->rl = nullptr;
            delete a; // Задача выполнена, она больше не пригодится
        }

        return removed;
    }
    static void deferOrGenerate(txtmpstskentity entity) {
        bool r = entity.ptr->generate(entity.tid, entity.realWidth, entity.realHeight);
        if (!r) {
            // Не удалось выполнить задачу
            // Придется отложить
            entity.ptr->rl = new txtmpstskentity(entity);

            TaskQueue::make({defer_call, static_cast<void*>(entity.ptr->rl)});
        }

        //std::cout << "[Client] r " << (r ? "true" : "false") << std::endl;
    }
    void cancel_if_needed() {
        if (rl != nullptr) {
            // Планировалось
            rl->ptr = nullptr;
        }
    }



    ~TextureMipmaps() {
        // Важно, если структура будет переносимой или чтото в таком духе, где он будет храниться явно не так, 
        // надо убрать декструктор
        /*#define D(X) \
            if (bgfx::isValid(x##X)) bgfx::destroy(x##X); \
            if (bgfx::isValid(frameX##X)) bgfx::destroy(frameX##X)

        D(2);D(4);D(8);D(16);

        #undef D*/
        if (initialised) {
            auto it = b.begin();
            while (it != b.end()) {
                bgfx::destroy(it->fb);
                delete it->a;
                it++;
            }
        }

        cancel_if_needed();
    }
};