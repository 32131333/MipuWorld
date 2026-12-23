#pragma once

#include "../../engine/assetmanager/AssetManager.hpp"
#include "../../engine/assetmanager/AssetTypes/Image.hpp"
#include "../idk/ClientImageImport.hpp"
#include "../idk/values.hpp"
#include "../idk/some.hpp"

#include "RIEntity.hpp"

#include <RmlUi/Core.h>
extern bgfx::TextureHandle NoTextureFallback;
extern int drawableWidth;
extern int drawableHeight;

extern bgfx::ProgramHandle RmlUiRenderProgram;
extern bgfx::ViewId globalViewId;

#include <cstdint>

class RenderInterface_ : public Rml::RenderInterface {
private:

    struct RIGeomEntity {
        bgfx::VertexBufferHandle v = BGFX_INVALID_HANDLE;
        bgfx::IndexBufferHandle i = BGFX_INVALID_HANDLE;
    };

    
    bool scissor_enabled_ = false;
    Rml::Rectanglei scissor_region_ = {};

    Rml::Matrix4f transform = Rml::Matrix4f::Identity(); // < Вот оно-то зло окоянное, инициализация, погубило мне всё
public:
    RenderInterface_() : Rml::RenderInterface() {}

    Rml::TextureHandle LoadTexture(Rml::Vector2i& dimensions, const Rml::String& source) override {
        auto asset = MipuWorldAssetManager::use(source);
        //if (!asset.second->isRawReady.load()) asset.second->getting_thread.join();

        if (!asset.second->isRawReady.load()) {
            RIEntity* e = new RIEntity{RILoadedTextureType::Placeholder, (uintptr_t)asset.second};
            asset.second->Imported[2].write(e);
            dimensions.x = 1;
            dimensions.y = 1;

            return (Rml::TextureHandle)e;
        } else {
            if (!asset.second->isSuccesfullyLoaded) {
                MipuWorldAssetManager::unuse(asset.first);
                return 0;
            }
            
            if (asset.second->confirmedType == MipuWorldAssetManager::AssetType::Image) {
                //auto* data = asset.second->Imported[1].get<ClientImageImport::Data>(); // В этой структуре живёт уже импортированный через bgfx текстура
                auto* state = asset.second->Imported[0].get<MipuWorldAssetManager::AssetTypes::Image::State>(); // Тут хрнаятся декодированные данные

                dimensions.x = state->width;
                dimensions.y = state->height;

                RIEntity* e = new RIEntity{RILoadedTextureType::Asset, (uintptr_t)asset.second};
                asset.second->Imported[2].write(e);

                return (Rml::TextureHandle)e;
            } else {
                // Система не подтвердила файл или не прочла, как изображение
                MipuWorldAssetManager::unuse(asset.first);
                return 0;
            }
        }
    }

    Rml::TextureHandle GenerateTexture(Rml::Span<const Rml::byte> source,
                                   Rml::Vector2i source_dimensions) override {
        const uint32_t w = (uint32_t)source_dimensions.x;
        const uint32_t h = (uint32_t)source_dimensions.y;
        const uint32_t bytes = w * h * 4u;

        if (source.size() < bytes) return 0;   // защита от мусора

        const bgfx::Memory* mem = bgfx::copy(source.data(), bytes);
        bgfx::TextureHandle tex = bgfx::createTexture2D(
            (uint16_t)w, (uint16_t)h,
            false, 1, bgfx::TextureFormat::RGBA8, 0, mem
        );
        if (!bgfx::isValid(tex)) return 0;

        RIEntity* e = new RIEntity{RILoadedTextureType::Generated, (uintptr_t)tex.idx};
        return (Rml::TextureHandle)e;
    }

    void ReleaseTexture(Rml::TextureHandle texture) override {
        if (texture == 0) return;
        RIEntity* e = (RIEntity*)texture;

        if (e->type == RILoadedTextureType::Asset || e->type == RILoadedTextureType::Placeholder) {
            MipuWorldAssetManager::Asset* aptr = (MipuWorldAssetManager::Asset*)e->addr;
            MipuWorldAssetManager::unuse(aptr);
            // Освобождение, зная адрес ассета. Текстура удалится, если она не используется
            // перегруженная функция

            aptr->Imported[2].write(nullptr);
        } else if (e->type == RILoadedTextureType::Generated) {
            auto idx = (uint16_t)e->addr;
            bgfx::destroy((bgfx::TextureHandle){idx});
        }

        // С типом RILoadedTextureType::Placeholder ничего не делаем

        delete e;
    }

    Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex> vertices,
                                                Rml::Span<const int> indices) override {
        std::vector<PosColTexCoordVertex> v;
        for (const auto& a : vertices) {
            v.push_back({
                a.position.x,a.position.y,0,
                a.colour.red, a.colour.green, a.colour.blue, a.colour.alpha,
                a.tex_coord.x,a.tex_coord.y
            });
        }

        const bgfx::Memory* vmem = bgfx::copy(v.data(), (uint32_t)(sizeof(PosColTexCoordVertex) * v.size()));
        bgfx::VertexBufferHandle v_ = bgfx::createVertexBuffer(vmem, PosColTexCoordVertex::ms_layout);
        
        const bgfx::Memory* imem = bgfx::copy(indices.data(), (uint32_t)(sizeof(int) * indices.size()));
        bgfx::IndexBufferHandle i_ = bgfx::createIndexBuffer(imem, BGFX_BUFFER_INDEX32);

        RIGeomEntity* e = new RIGeomEntity{v_, i_};
        return (Rml::CompiledGeometryHandle)e;
    }

    void ReleaseGeometry(Rml::CompiledGeometryHandle geometry) override {
        if (geometry == 0) return;
        RIGeomEntity* e = (RIGeomEntity*)geometry;
        bgfx::destroy(e->v);
        bgfx::destroy(e->i);
        delete e;
    }

    void EnableScissorRegion(bool enable) override {
        scissor_enabled_ = enable;
        if (!enable) {
            bgfx::setScissor(0, 0, drawableWidth, drawableHeight);
        }
    }

    void SetScissorRegion(Rml::Rectanglei region) override {
        scissor_region_ = region;
        if (scissor_enabled_) {
            bgfx::setScissor(region.Left(), region.Top(), region.Width(), region.Height());
        }
    }

    void RenderGeometry(Rml::CompiledGeometryHandle geometry, Rml::Vector2f translation, Rml::TextureHandle texture) override {
        RIGeomEntity* geo = (RIGeomEntity*)geometry;
        RIEntity* et = (RIEntity*)texture;

        bool hasTexture = texture != 0;

        
        bgfx::setVertexBuffer(0, geo->v);
        bgfx::setIndexBuffer(geo->i);

        bgfx::TextureHandle tex = NoTextureFallback;
        TextureMipmaps* mips = nullptr;

        if (hasTexture) {
            switch (et->type) {
                case RILoadedTextureType::Asset: {
                    MipuWorldAssetManager::Asset* a = (MipuWorldAssetManager::Asset*)et->addr;
                    tex = a->Imported[1].get<ClientImageImport::Data>()->texture;
                    mips = &(a->Imported[1].get<ClientImageImport::Data>()->mipmaps);
                    break;
                }
                case RILoadedTextureType::Generated: {
                    tex = bgfx::TextureHandle{(uint16_t)et->addr};
                    break;
                }
                case RILoadedTextureType::Placeholder: {
                    hasTexture = false;
                    break;
                }
            }
        } // Надо передать в шейдер шо текстура может быть да типо да без текстуры

        float meshData[4] = {
            hasTexture ? 1.0f : 0.0f,
            translation.x, translation.y,
            (mips != nullptr && mips->ready) ? 1.0f : 0.0f
        };
        bgfx::setUniform(u_MeshParams, meshData);

        if (mips != nullptr && mips->ready) {
            mips->readyUniforms();
        }

        bgfx::setTexture(0, s_gBufferAlbedo, tex); // Мне лень регистрировать новые юниформы

        float transformData[16];
        std::memcpy(transformData, transform.data(), sizeof(float)*16);
        bgfx::setUniform(u_MeshGlobalTransform, transformData);


        auto state = BGFX_STATE_WRITE_RGB
             | BGFX_STATE_WRITE_A
             | BGFX_STATE_MSAA;

        if (hasTexture && et->type == RILoadedTextureType::Generated) {
            // Похоже, RmlUi уже отдает в Premultiplied Alpha
            // Что с моими изображениями - не знаю, поэтому введу разделение состояний
            // Мой клиент проосто загружает изображения в таком виде, какие они и пришли
            // Здесь основная проблема - тексты "грязные"

            // vscode опять вытротлился и не работают подсказки, поэтому я буду гадать бленды
            state |= BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA);
        } else {
            state |= BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA);
        }

        bgfx::setState(state);

        bgfx::submit(globalViewId, RmlUiRenderProgram);
    }

    void SetTransform(const Rml::Matrix4f* _transform) {
        if (_transform) {
            transform = *_transform;
        } else {
            transform = Rml::Matrix4f::Identity();
        }
    }
};