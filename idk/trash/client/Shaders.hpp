#pragma once

#include <vector>
#include <random>
#include <Magnum/GL/Mesh.h>
#include <Magnum/GL/Texture.h>
#include <Magnum/GL/Framebuffer.h>
#include <Magnum/GL/Renderbuffer.h>
#include <Magnum/GL/Renderer.h>
#include <Magnum/GL/DefaultFramebuffer.h>
#include <Magnum/Primitives/Square.h>
#include <Magnum/MeshTools/Compile.h>

#include "../engine/structures/coords.hpp"
#include "../engine/structures/color.hpp"
#include "../engine/instance/Instance.hpp"
#include "Shaders.hpp"

using namespace Magnum::Math::Literals;

typedef std::unordered_map<std::string, std::vector<Magnum::GL::Mesh>> MeshMap;
typedef std::unordered_map<std::string, std::vector<Magnum::GL::Texture2D>> TextureMap;

struct RenderState {
    PhongFogShader objectShader;
    SkyGradientShader skyShader;

    // Полноэкранный квад для неба и постобработки
    Magnum::GL::Mesh fullscreenQuad{
        Magnum::MeshTools::compile(Magnum::Primitives::squareSolid(2.0f))
    };

    // Для SSAO (позже)
    Magnum::GL::Texture2D depthTexture;
    Magnum::GL::Framebuffer sceneFbo{{{}, {1024, 768}}};
    Magnum::GL::Texture2D sceneColor;
    Magnum::GL::Renderbuffer depthRenderbuffer;

    std::vector<Magnum::Vector3> ssaoKernel;
    int kernelSize = 32;
    float radius = 0.5f;
    float bias = 0.025f;

    void init(const Magnum::Vector2i& initialViewport) {
        // В Magnum 2020 текстура и рендербуфер создаются без предварительного setStorage,
        // они будут выделены при attach к FBO. Но для ясности можно задать размер сразу.
        sceneColor.setStorage(1, Magnum::GL::TextureFormat::RGBA, initialViewport);
        depthRenderbuffer.setStorage(Magnum::GL::RenderbufferFormat::DepthComponent, initialViewport);
        sceneFbo.attachTexture(Magnum::GL::Framebuffer::ColorAttachment{0}, sceneColor, 0);
        sceneFbo.attachRenderbuffer(Magnum::GL::Framebuffer::BufferAttachment::Depth, depthRenderbuffer);
        CORRADE_INTERNAL_ASSERT(sceneFbo.checkStatus(Magnum::GL::FramebufferTarget::Draw) ==
                                Magnum::GL::Framebuffer::Status::Complete);

        // Ядро SSAO
        std::default_random_engine gen;
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);
        for (int i = 0; i < kernelSize; ++i) {
            Magnum::Vector3 sample(dist(gen)*2.0f - 1.0f,
                                   dist(gen)*2.0f - 1.0f,
                                   dist(gen));
            sample = sample.normalized();
            float scale = float(i)/kernelSize;
            scale = Magnum::Math::lerp(0.1f, 1.0f, scale*scale);
            sample *= scale;
            ssaoKernel.push_back(sample);
        }
    }

    void resizeViewport(const Magnum::Vector2i& size) {
        sceneColor.setStorage(1, Magnum::GL::TextureFormat::RGBA, size);
        depthRenderbuffer.setStorage(Magnum::GL::RenderbufferFormat::DepthComponent, size);
        sceneFbo.attachTexture(Magnum::GL::Framebuffer::ColorAttachment{0}, sceneColor, 0);
        sceneFbo.attachRenderbuffer(Magnum::GL::Framebuffer::BufferAttachment::Depth, depthRenderbuffer);
    }
};

// Глобальный экземпляр (просьба простить, но для простоты)
static RenderState renderState;

// Рендер одной детали
inline void DrawPart(Instance& part, MeshMap& models, TextureMap& textures,
                     const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    CFrame cf = std::get<CFrame>(part.getCorrectlyProperty("CFrame"));
    Vec3 size = std::get<Vec3>(part.getCorrectlyProperty("Size"));
    Color4 color = std::get<Color4>(part.getCorrectlyProperty("Color"));
    int shapeIdx = std::get<int>(part.getCorrectlyProperty("Shape"));
    float emissive = std::get<float>(part.getCorrectlyProperty("Emissive"));

    Magnum::Matrix4 model = Magnum::Matrix4::translation({cf.position.x, cf.position.y, cf.position.z})
                  * Magnum::Matrix4::rotationZ(Magnum::Deg(cf.rotation.roll))
                  * Magnum::Matrix4::rotationY(Magnum::Deg(cf.rotation.yaw))
                  * Magnum::Matrix4::rotationX(Magnum::Deg(cf.rotation.pitch))
                  * Magnum::Matrix4::scaling({size.x * 0.5f, size.y * 0.5f, size.z * 0.5f});

    Magnum::Color3 albedo{color.r/255.0f, color.g/255.0f, color.b/255.0f};
    Magnum::Color3 ambientTerm = albedo * emissive; // outdoorAmbient добавится в шейдере
    Magnum::Color3 diffuseTerm = albedo;
    Magnum::Color3 specColor{0.3f};

    auto& shader = renderState.objectShader;
    shader.setModelMatrix(model)
         .setViewMatrix(view)
         .setProjectionMatrix(projection)
         .setNormalMatrix(model.normalMatrix())
         .setDiffuseColor({diffuseTerm.r(), diffuseTerm.g(), diffuseTerm.b(), color.a/255.0f})
         .setAmbientColor({ambientTerm.r(), ambientTerm.g(), ambientTerm.b(), 1.0f})
         .setSpecularColor(specColor)
         .setShininess(80.0f * (1.0f - std::max(0.0f, emissive)));

    if (part.isA("MeshPart") && models.count(std::get<std::string>(part.getCorrectlyProperty("Asset")))) {
        std::string asset = std::get<std::string>(part.getCorrectlyProperty("Asset"));
        auto& meshes = models.at(asset);
        auto& texs = textures.count(asset) ? textures.at(asset) : textures.at("d");
        for (size_t i = 0; i < meshes.size(); ++i) {
            if (i < texs.size()) {
                shader.bindDiffuseTexture(texs[i]);
            } else {
                textures.at("d")[0].bind(0);
                shader.bindDiffuseTexture(textures.at("d")[0]);
            }
            shader.draw(meshes[i]);
        }
    } else {
        auto& prims = models.at("Primitives");
        auto& texs = textures.at("d");
        texs[0].bind(0);
        shader.bindDiffuseTexture(texs[0])
             .setDiffuseColor({diffuseTerm.r(), diffuseTerm.g(), diffuseTerm.b(), color.a/255.0f})
             .setAmbientColor({ambientTerm.r(), ambientTerm.g(), ambientTerm.b(), 1.0f})
             .draw(prims[shapeIdx >= prims.size() ? 0 : shapeIdx]);
    }
}

// Градиентное небо
inline void drawSky(Instance& lightning) {
    Color4 skyTop = std::get<Color4>(lightning["SkyTopColor"]);
    Color4 skyHorizon = std::get<Color4>(lightning["SkyHorizonColor"]);
    Color4 skyBottom = std::get<Color4>(lightning["SkyBottomColor"]);
    bool useGradient = std::get<bool>(lightning["UseGradientSky"]);
    Color4 clearColor = std::get<Color4>(lightning["SkyColor"]);

    Magnum::GL::Renderer::disable(Magnum::GL::Renderer::Feature::DepthTest);
    Magnum::GL::Renderer::disable(Magnum::GL::Renderer::Feature::FaceCulling);
    Magnum::GL::Renderer::setBlendFunction(Magnum::GL::Renderer::BlendFunction::One,
                                           Magnum::GL::Renderer::BlendFunction::Zero);

    renderState.skyShader
        .setColorTop({skyTop.r/255.f, skyTop.g/255.f, skyTop.b/255.f})
        .setColorHorizon({skyHorizon.r/255.f, skyHorizon.g/255.f, skyHorizon.b/255.f})
        .setColorBottom({skyBottom.r/255.f, skyBottom.g/255.f, skyBottom.b/255.f})
        .setUseGradient(useGradient)
        .setFallbackClear({clearColor.r/255.f, clearColor.g/255.f, clearColor.b/255.f})
        .draw(renderState.fullscreenQuad);

    Magnum::GL::Renderer::enable(Magnum::GL::Renderer::Feature::DepthTest);
    Magnum::GL::Renderer::enable(Magnum::GL::Renderer::Feature::FaceCulling);
    Magnum::GL::Renderer::setBlendFunction(Magnum::GL::Renderer::BlendFunction::SourceAlpha,
                                           Magnum::GL::Renderer::BlendFunction::OneMinusSourceAlpha);
}

// Рекурсивная отрисовка мировых объектов
inline void drawWorldObjects(Instance& world, MeshMap& models, TextureMap& textures,
                             const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    for (Instance* child : world.children) {
        if (child->isA("BasePart"))
            DrawPart(*child, models, textures, view, projection);
        if (child->isA("World"))
            drawWorldObjects(*child, models, textures, view, projection);
    }
}

// Полный кадр
inline void renderFrame(Instance* Root, MeshMap& models, TextureMap& textures,
                        const Magnum::Matrix4& view, const Magnum::Matrix4& projection,
                        const Magnum::Vector3& cameraPos) {
    // 1. Небо
    for (Instance* child : Root->children) {
        if (child->isA("Lightning")) {
            drawSky(*child);
            break;
        }
    }

    // 2. Настройка шейдера объектов
    Instance* lightning = nullptr;
    for (Instance* child : Root->children) {
        if (child->isA("Lightning")) { lightning = child; break; }
    }

    auto& shader = renderState.objectShader;
    shader.setLightPosition({1000.0f, 2000.0f, 1000.0f});
    shader.setLightColor({1.0f, 1.0f, 1.0f} *
        (lightning ? std::get<float>(lightning->getCorrectlyProperty("Brightness")) : 1.0f));
    shader.setCameraPosition(cameraPos);

    if (lightning) {
        bool fog = std::get<bool>(lightning->getCorrectlyProperty("FogEnabled"));
        Color4 fogCol = std::get<Color4>(lightning->getCorrectlyProperty("FogColor"));
        float fogStart = std::get<float>(lightning->getCorrectlyProperty("FogStart"));
        float fogEnd = std::get<float>(lightning->getCorrectlyProperty("FogEnd"));
        shader.setFogEnabled(fog);
        shader.setFogColor({fogCol.r/255.f, fogCol.g/255.f, fogCol.b/255.f});
        shader.setFogRange(fogStart, fogEnd);
        shader.setOutdoorAmbient(std::get<float>(lightning->getCorrectlyProperty("OutdoorAmbient")));
    } else {
        shader.setFogEnabled(false);
    }

    // 3. Рендер миров в FBO
    Magnum::GL::defaultFramebuffer.bind();
    renderState.sceneFbo.bind();
    Magnum::GL::Renderer::setClearColor({0,0,0,0});
    renderState.sceneFbo.clear(Magnum::GL::FramebufferClear::Color | Magnum::GL::FramebufferClear::Depth);

    for (Instance* child : Root->children) {
        if (child->isA("World")) {
            drawWorldObjects(*child, models, textures, view, projection);
        }
    }

    // 4. Обратно на экран
    Magnum::GL::defaultFramebuffer.bind();
    // Здесь позже можно применить SSAO или GUI
}