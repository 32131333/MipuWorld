#pragma once

#include "../../engine/assetmanager/AssetManager.hpp"
#include "../../engine/assetmanager/AssetTypes/Image.hpp"
#include "../idk/ClientImageImport.hpp"
#include "../values.hpp"

extern bgfx::TextureHandle NoTextureFallback;
extern int drawableWidth;
extern int drawableHeight;

extern bgfx::ProgramHandle RmlUiRenderProgram;

#include <cstdint>

class RenderInterface_ : public Rml::RenderInterface {
private:
    enum class RILoadedTextureType : uint8_t {
        Asset, Generated
    };
    struct RIEntity {
        RILoadedTextureType type;
        uintptr_t addr = 0;
    };

    struct RIGeomEntity {
        bgfx::VertexBufferHandle v = BGFX_INVALID_HANDLE;
        bgfx::IndexBufferHandle i = BGFX_INVALID_HANDLE;
    };

    
    bool scissor_enabled_ = false;
    Rml::Rectanglei scissor_region_ = {0, 0, 0, 0};
public:
    RenderInterface_() : Rml::RenderInterface() {}

    Rml::TextureHandle LoadTexture(Rml::Vector2i& dimensions, const Rml::String& source) override {
        auto asset = MipuWorldAssetManager::use(source);
        if (!asset.second->isRawReady.load()) asset.second->getting_thread.join();

        if (!asset.second->isSuccesfullyLoaded) {
            MipuWorldAssetManager::unuse(asset.first);
            return 0;
        }

        asset.second->forceHandle();
        if (asset.second->confirmedType == MipuWorldAssetManager::AssetType::Image) {
            //auto* data = asset.second->Imported[1].get<ClientImageImport::Data>(); // В этой структуре живёт уже импортированный через bgfx текстура
            auto* state = asset.second->Imported[0].get<MipuWorldAssetManager::AssetTypes::Image::State>(); // Тут хрнаятся декодированные данные

            dimensions.x = state->width;
            dimensions.y = state->height;

            RIEntity* e = new RIEntity{RILoadedTextureType::Asset, asset.second};

            return (Rml::TextureHandle)e;
        } else {
            // Система не подтвердила файл или не прочла, как изображение
            MipuWorldAssetManager::unuse(asset.first);
            return 0;
        }
    }

    TextureHandle GenerateTexture(Rml::Span<const Rml::byte> source,
                                   Rml::Vector2i source_dimensions) override {
        const uint32_t stride = source_dimensions.x * 4;
        std::vector<uint8_t> flipped(stride * source_dimensions.y);
        for (int y = 0; y < source_dimensions.y; ++y) {
            std::memcpy(flipped.data() + y * stride,
                        source.data() + (source_dimensions.y - 1 - y) * stride,
                        stride);
        }

        const bgfx::Memory* mem = bgfx::copy(flipped.data(), (uint32_t)flipped.size());
        bgfx::TextureHandle tex = bgfx::createTexture2D(
            (uint16_t)source_dimensions.x, (uint16_t)source_dimensions.y,
            false, 1, bgfx::TextureFormat::RGBA8, 0, mem
        );


        RIEntity* e = new RIEntity{RILoadedTextureType::Generated, tex.idx};
        return (Rml::TextureHandle)e;
    }

    void ReleaseTexture(Rml::TextureHandle texture) override {
        if (texture == 0) return;
        RIEntity* e = (RIEntity*)texture;

        if (e->type == RILoadedTextureType::Asset) {
            MipuWorldAssetManager::Asset* aptr = (MipuWorldAssetManager::Asset*)e->addr;
            MipuWorldAssetManager::unuse(aptr);
            // Освобождение, зная адрес ассета. Текстура удалится, если она не используется
            // перегруженная функция
        } else if (e->type == RILoadedTextureType::Generated) {
            auto idx = (uint16_t)e->addr;
            bgfx::destroy((bgfx::TextureHandle){idx});
        }

        delete e;
    }

    CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex> vertices,
                                                Rml::Span<const int> indices) override {
        std::vector<PosColTextCoordVertex> v;
        for (const auto& a : vertices) {
            v.push_back({
                a.position.x,a.position.y,0,
                a.colour.red, a.colour.green, a.colour.blue, a.colour.alpha,
                a.tex_coord.x,a.tex_coord.y
            });
        }

        const bgfx::Memory* vmem = bgfx::copy(v.data(), (uint32_t)(sizeof(PosColTextCoordVertex) * v.size()));
        bgfx::VertexBufferHandle v_ = bgfx::createVertexBuffer(vmem, PosColTextCoordVertex::ms_layout);
        
        const bgfx::Memory* imem = bgfx::copy(indices.data(), (uint32_t)(sizeof(int) * indices.size()));
        bgfx::IndexBufferHandle i_ = bgfx::createIndexBuffer(imem, BGFX_BUFFER_INDEX32);

        RIGeomEntity* e = new RIGeomEntity{v_, i_};
        return (CompiledGeometryHandle)e;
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
            bgfx::setScissor(region.x, region.y, region.width, region.height);
        }
    }

    void RenderGeometry(Rml::CompiledGeometryHandle geometry, Rml::Vector2f translation, Rml::TextureHandle texture) override {
        const int pass = 13; // <- МНЕИ НАДА НЕ ЗАБЫТЬ УКАЗАТЬ ПРОХОД, ЕСЛИ ТАКОВОЕ ИСПОЛЬЗУИТСЯ

        RIGeomEntity* geo = (RIGeomEntity*)geometry;
        RIEntity* et = (RIEntity*)texture;

        bool hasTexture = texture != 0;

        
        bgfx::setVertexBuffer(0, geo->v);
        bgfx::setIndexBuffer(geo->i);

        bgfx::TextureHandle tex = NoTextureFallback;
        if (hasTexture) {
            switch (e->type) {
                case RILoadedTextureType::Asset: {
                    MipuWorldAssetManager::Asset* a = (MipuWorldAssetManager::Asset*)et->addr;
                    tex = asset->Imported[1].get<ClientImageImport::Data>()->texture;
                    break;
                }
                case RILoadedTextureType::Generated: {
                    tex = bgfx::TextureHandle{(uint16_t)et->addr};
                    break;
                }
            }
        } // Надо передать в шейдер шо текстура может быть да типо да без текстуры

        float meshData[4] = {
            hasTexture ? 1.0f : 0.0f,
            0.0f,0.0f,0.0f
        };
        bgfx::setUniform(u_MeshParams, meshData);

        bgfx::setTexture(0, s_gBufferAlbedo, tex); // Мне лень регистрировать новые юниформы

        float transformData[4] = {translation.x, translation.y, 0.0f, 0.0f};
        bgfx::setUniform(u_MeshGlobalTransform, transformData);


        auto state = BGFX_STATE_WRITE_RGB
             | BGFX_STATE_WRITE_A
             | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA);
        bgfx::setState(state);


        bgfx::submit(pass, RmlUiRenderProgram);
    }
};