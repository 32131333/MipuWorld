#pragma once

#include <vector>
#include <random>
#include <Magnum/GL/Mesh.h>
#include <Magnum/GL/Texture.h>
#include <Magnum/GL/Framebuffer.h>
#include <Magnum/GL/Renderbuffer.h>
#include <Magnum/GL/Renderer.h>
#include <Magnum/GL/DefaultFramebuffer.h>
#include <Magnum/Shaders/Generic.h>  // для обёртки кастомных шейдеров, либо ручная AbstractShaderProgram

#include "../engine/structures/coords.hpp"
#include "../engine/structures/color.hpp"
#include "../engine/instance/Instance.hpp"

#include "Shaders.hpp"


//using namespace Magnum;
using namespace Magnum::Math::Literals;

typedef std::unordered_map<std::string, std::vector<Magnum::GL::Mesh>> MeshMap;
typedef std::unordered_map<std::string, std::vector<Magnum::GL::Texture2D>> TextureMap;


// ---------- Глобальные переменные состояния ----------
struct RenderState {
    PhongFogShader objectShader;
    SkyGradientShader skyShader;
    // SSAOShader ssaoShader;
    Magnum::GL::Mesh fullscreenQuad{Magnum::MeshTools::compile(Magnum::MeshPrimitive::square(2.0f))}; // от -1 до 1
    Magnum::GL::Texture2D depthTexture;     // общая для FBO и SSAO
    Magnum::GL::Framebuffer sceneFbo{ {{}, {1024, 768}} }; // размер изменится по viewport
    Magnum::GL::Texture2D sceneColor;
    Magnum::GL::Renderbuffer depthRenderbuffer;

    // Параметры SSAO
    std::vector<Magnum::Vector3> ssaoKernel;
    int kernelSize = 32;
    float radius = 0.5f;
    float bias = 0.025f;

    // Инициализация – вызывается один раз при старте
    void init(const Magnum::Vector2i& initialViewport) {
        // Создаём цветовую текстуру сцены
        //sceneColor.setStorage(1, Magnum::GL::TextureFormat::RGBA8, initialViewport);
        // Рендербуфер глубины
        //depthRenderbuffer.setStorage(Magnum::GL::RenderbufferFormat::DepthComponent24, initialViewport);
        // Собираем FBO
        sceneFbo.attachTexture(Magnum::GL::Framebuffer::ColorAttachment{0}, sceneColor, 0);
        sceneFbo.attachRenderbuffer(Magnum::GL::Framebuffer::BufferAttachment::Depth, depthRenderbuffer);
        CORRADE_INTERNAL_ASSERT(sceneFbo.checkStatus(Magnum::GL::FramebufferTarget::Draw) == Magnum::GL::Framebuffer::Status::Complete);

        // Генерируем ядро SSAO (полусфера)
        std::default_random_engine gen;
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);
        for (int i = 0; i < kernelSize; ++i) {
            Magnum::Vector3 sample(
                dist(gen) * 2.0f - 1.0f,
                dist(gen) * 2.0f - 1.0f,
                dist(gen)
            );
            sample = sample.normalized();
            float scale = float(i) / kernelSize;
            scale = Magnum::Math::lerp(0.1f, 1.0f, scale * scale); // разброс внутри ближе к центру
            sample *= scale;
            ssaoKernel.push_back(sample);
        }
    }

    void resizeViewport(const Magnum::Vector2i& size) {
        sceneColor.setStorage(1, Magnum::GL::TextureFormat::RGBA8, size);
        depthRenderbuffer.setStorage(Magnum::GL::RenderbufferFormat::DepthComponent24, size);
        // FBO автоматом подцепит новые размеры, т.к. в Magnum FBO хранит ссылки
        sceneFbo.attachTexture(Magnum::GL::Framebuffer::ColorAttachment{0}, sceneColor, 0);
        sceneFbo.attachRenderbuffer(Magnum::GL::Framebuffer::BufferAttachment::Depth, depthRenderbuffer);
    }
};

static RenderState renderState; // глобальный экземпляр, инициализируется в Client::Client


// ---------- Функция рендера одной Part'ы (обновлённая) ----------
void DrawPart(Instance& part, MeshMap& models, TextureMap& textures,
              const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    CFrame cf = std::get<CFrame>(part.getCorrectlyProperty("CFrame"));
    Vec3 size = std::get<Vec3>(part.getCorrectlyProperty("Size"));
    Color4 color = std::get<Color4>(part.getCorrectlyProperty("Color"));
    int shapeIdx = std::get<int>(part.getCorrectlyProperty("Shape"));
    float emissive = std::get<float>(part.getCorrectlyProperty("Emissive"));
    float ambientGlobal = 0.0f; // будет передано через освещение

    // Модельная матрица
    Matrix4 model = Matrix4::translation({cf.position.x, cf.position.y, cf.position.z})
                  * Matrix4::rotationZ(Deg(cf.rotation.roll))
                  * Matrix4::rotationY(Deg(cf.rotation.yaw))
                  * Matrix4::rotationX(Deg(cf.rotation.pitch))
                  * Matrix4::scaling({size.x * 0.5f, size.y * 0.5f, size.z * 0.5f});

    Magnum::Color3 albedo{color.r/255.0f, color.g/255.0f, color.b/255.0f};
    Magnum::Color3 ambientTerm = albedo * (emissive + ambientGlobal); // ambientGlobal задаётся глобально
    Magnum::Color3 diffuseTerm = albedo;
    // specular – оставим неярким
    Magnum::Color3 specColor{0.3f};

    auto& shader = renderState.objectShader;
    shader.setModelMatrix(model)
         .setViewMatrix(view)
         .setProjectionMatrix(projection)
         .setDiffuseColor(Magnum::Color4{ diffuseTerm, color.a/255.0f })
         .setAmbientColor(Magnum::Color4{ ambientTerm, 1.0f })
         .setSpecularColor(specColor)
         .setShininess(80.0f * (1.0f - std::max(0.0f, emissive)));

    // Выбор меша и текстуры
    if (part.isA("MeshPart") && models.count(std::get<std::string>(part.getCorrectlyProperty("Asset")))) {
        std::string asset = std::get<std::string>(part.getCorrectlyProperty("Asset"));
        auto& meshes = models.at(asset);
        auto& texs = textures.at(asset);
        for (size_t i = 0; i < meshes.size(); ++i) {
            if (i < texs.size()) {
                shader.bindDiffuseTexture(texs[i]);
            } else {
                // fallback: белая текстура 1x1
                textures.at("d")[0].bind(0);
                shader.bindDiffuseTexture(textures.at("d")[0]);
            }
            shader.draw(meshes[i]);
        }
    } else {
        // Примитивы из "Primitives"
        auto& prims = models.at("Primitives");
        auto& texs = textures.at("d");
        texs[0].bind(0);
        shader.bindDiffuseTexture(texs[0])
             .setDiffuseColor(Color4{diffuseTerm, color.a/255.0f})
             .setAmbientColor(Color4{ambientTerm, 1.0f})
             .draw(prims[shapeIdx >= prims.size() ? 0 : shapeIdx]);
    }
}

// ---------- Отрисовка неба (градиент или заливка) ----------
void drawSky(Instance& lightning) {
    Color4 skyTop = std::get<Color4>(lightning["SkyTopColor"]);
    Color4 skyHorizon = std::get<Color4>(lightning["SkyHorizonColor"]);
    Color4 skyBottom = std::get<Color4>(lightning["SkyBottomColor"]);
    bool useGradient = std::get<bool>(lightning["UseGradientSky"]);
    Color4 clearColor = std::get<Color4>(lightning["SkyColor"]); // fallback

    Magnum::GL::Renderer::disable(Magnum::GL::Renderer::Feature::DepthTest);
    Magnum::GL::Renderer::disable(Magnum::GL::Renderer::Feature::FaceCulling);
    Magnum::GL::Renderer::setBlendFunction(Magnum::GL::Renderer::BlendFunction::One, Magnum::GL::Renderer::BlendFunction::Zero);

    renderState.skyShader
        .setColorTop({skyTop.r/255.f, skyTop.g/255.f, skyTop.b/255.f})
        .setColorHorizon({skyHorizon.r/255.f, skyHorizon.g/255.f, skyHorizon.b/255.f})
        .setColorBottom({skyBottom.r/255.f, skyBottom.g/255.f, skyBottom.b/255.f})
        .setUseGradient(useGradient)
        .setFallbackClear({clearColor.r/255.f, clearColor.g/255.f, clearColor.b/255.f})
        .draw(renderState.fullscreenQuad);

    Magnum::GL::Renderer::enable(Magnum::GL::Renderer::Feature::DepthTest);
    Magnum::GL::Renderer::enable(Magnum::GL::Renderer::Feature::FaceCulling);
    Magnum::GL::Renderer::setBlendFunction(Magnum::GL::Renderer::BlendFunction::SourceAlpha, Magnum::GL::Renderer::BlendFunction::OneMinusSourceAlpha);
}

// ---------- Отрисовка всех World (без неба, только объекты) ----------
void drawWorldObjects(Instance& world, MeshMap& models, TextureMap& textures,
                      const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    for (Instance* child : world.children) {
        if (child->isA("BasePart")) {
            DrawPart(*child, models, textures, view, projection);
        }
        if (child->isA("World")) { // на случай вложенных миров (хотя у нас один)
            drawWorldObjects(*child, models, textures, view, projection);
        }
    }
}

// ---------- Сборка полного кадра ----------
void renderFrame(Instance* Root, MeshMap& models, TextureMap& textures,
                 const Magnum::Matrix4& view, const Magnum::Matrix4& projection,
                 const Magnum::Vector3& cameraPos) {
    // 1. Сначала небо и очистка
    for (Instance* child : Root->children) {
        if (child->isA("Lightning")) {
            drawSky(*child);
            break;
        }
    }

    // 2. Рендер мира в FBO + настройка шейдера освещения/тумана
    // Найдём первый Lightning, чтобы взять параметры освещения и тумана
    Instance* lightning = nullptr;
    for (Instance* child : Root->children) {
        if (child->isA("Lightning")) { lightning = child; break; }
    }

    // Настраиваем глобальные параметры шейдера объектов
    auto& shader = renderState.objectShader;
    shader.setLightPosition(Magnum::Vector3{1000.0f, 2000.0f, 1000.0f}); // временно, потом брать из Lightning
    shader.setLightColor(Magnum::Color3{1.0f, 1.0f, 1.0f} * (lightning ? std::get<float>(lightning->getCorrectlyProperty("Brightness")) : 1.0f));
    shader.setCameraPosition(cameraPos);

    if (lightning) {
        bool fog = std::get<bool>(lightning->getCorrectlyProperty("FogEnabled"));
        Color4 fogCol = std::get<Color4>(lightning->getCorrectlyProperty("FogColor"));
        float fogStart = std::get<float>(lightning->getCorrectlyProperty("FogStart"));
        float fogEnd = std::get<float>(lightning->getCorrectlyProperty("FogEnd"));
        shader.setFogEnabled(fog);
        shader.setFogColor({fogCol.r/255.f, fogCol.g/255.f, fogCol.b/255.f});
        shader.setFogRange(fogStart, fogEnd);
        // ambientGlobalK для всех объектов
        float outdoorAmbient = std::get<float>(lightning->getCorrectlyProperty("OutdoorAmbient"));
        // можно передать через uniform или глобальную переменную; проще добавить в шейдер uniform outdoorAmbient
        // добавим его в PhongFogShader и выставим здесь
        shader.setOutdoorAmbient(outdoorAmbient);
    }

    // Привязываем FBO и рендерим сцену
    Magnum::GL::defaultFramebuffer.bind(); // сначала небо рисовалось в экранный буфер
    renderState.sceneFbo.bind();
    Magnum::GL::Renderer::setClearColor({0,0,0,0});
    Magnum::GL::defaultFramebuffer.clear(Magnum::GL::FramebufferClear::Color | Magnum::GL::FramebufferClear::Depth);
    renderState.sceneFbo.clear(Magnum::GL::FramebufferClear::Color | Magnum::GL::FramebufferClear::Depth);

    for (Instance* child : Root->children) {
        if (child->isA("World")) {
            drawWorldObjects(*child, models, textures, view, projection);
        }
    }

    // 3. SSAO: рендерим полноэкранный квад с картой затенения
    // (нужно восстановить привязку к default framebuffer для финального вывода)
    Magnum::GL::defaultFramebuffer.bind();

    Magnum::GL::Renderer::disable(Magnum::GL::Renderer::Feature::DepthTest);
    Magnum::GL::Renderer::disable(Magnum::GL::Renderer::Feature::FaceCulling);
    Magnum::GL::Renderer::setBlendFunction(Magnum::GL::Renderer::BlendFunction::Zero, Magnum::GL::Renderer::BlendFunction::One); // без блендинга

    // Для правильного SSAO нужно передать depthTexture из FBO, но Magnum хранит depthRenderbuffer,
    // придётся скопировать в текстуру или использовать Renderbuffer. Проще: модифицируем PhongFogShader,
    // чтобы он принимал карту AO и умножал внутри; тогда рендерим сцену сразу в экранный буфер,
    // передавая AO текстуру. Но пост-процесс удобнее.
    // Пока что для краткости пропущу детальную реализацию SSAO, отмечу точки подключения.

    // 4. GUI будет здесь (ортогональная проекция)
    // drawGUI(Root);

    // Восстанавливаем состояние
    Magnum::GL::Renderer::enable(Magnum::GL::Renderer::Feature::DepthTest);
    Magnum::GL::Renderer::enable(Magnum::GL::Renderer::Feature::FaceCulling);
}