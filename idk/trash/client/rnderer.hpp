#pragma once

#include <optional>
#include <unordered_map>
#include <vector>
#include <Magnum/GL/Mesh.h>
#include <Magnum/Shaders/Phong.h>
#include <Magnum/Math/Angle.h>
#include <Magnum/Math/Color.h>
#include <Magnum/Math/Matrix4.h>
#include <Magnum/GL/Renderer.h>
#include <Magnum/GL/DefaultFramebuffer.h>
#include <Magnum/GL/Texture.h>

using namespace Magnum::Math::Literals; // Для 45.0_degf и т.д.
//typedef std::unordered_map<std::string, Magnum::GL::Mesh> MeshMap;
//typedef std::unordered_map<std::string, Magnum::GL::Texture2D> TextureMap;

typedef std::unordered_map<std::string, std::vector<Magnum::GL::Mesh>> MeshMap;
typedef std::unordered_map<std::string, std::vector<Magnum::GL::Texture2D>> TextureMap;


#include "../engine/structures/coords.hpp"
#include "../engine/structures/color.hpp"
#include "../engine/instance/Instance.hpp"



float brightness = 1.0f;
float ambientGlobalK = 0.0f;





void DrawPart(Instance& part, MeshMap& Meshes, TextureMap& Textures, Magnum::Shaders::Phong& shader, const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    CFrame cf = std::get<CFrame>(part.getCorrectlyProperty("CFrame"));
    Vec3 size = std::get<Vec3>(part.getCorrectlyProperty("Size"));
    Color4 color = std::get<Color4>(part.getCorrectlyProperty("Color"));
    int PrimitiveType = std::get<int>(part.getCorrectlyProperty("Shape"));

    // Свойства материала
    float Emissive = std::get<float>(part.getCorrectlyProperty("Emissive"));


    float amb = Emissive+ambientGlobalK;
    float b = std::max(Emissive, brightness);

    Magnum::Matrix4 modelMatrix = Magnum::Matrix4::translation({cf.position.x, cf.position.y, cf.position.z})
                    * Magnum::Matrix4::rotationZ(Magnum::Deg(cf.rotation.roll))
                    * Magnum::Matrix4::rotationY(Magnum::Deg(cf.rotation.yaw))
                    * Magnum::Matrix4::rotationX(Magnum::Deg(cf.rotation.pitch))
                    * Magnum::Matrix4::scaling({size.x * 0.5f, size.y * 0.5f, size.z * 0.5f});

    Magnum::Color4 clr{
        color.r/255.f * b,
        color.g/255.f * b,
        color.b/255.f * b,
        color.a/255.f
    };
    Magnum::Color4 clearClr{
        1.0f * b,
        1.0f * b,
        1.0f * b,
        1.0f
    };

    

    shader
        .setTransformationMatrix(view * modelMatrix)
        .setNormalMatrix((view * modelMatrix).normalMatrix())
        .setProjectionMatrix(projection)
        .setShininess(80.0f * (std::max(0.0f, 1.0f - Emissive)));

    if (part.isA("MeshPart") && Meshes.count(std::get<std::string>(part.getCorrectlyProperty("Asset")))) {
        std::string assetName = std::get<std::string>(part.getCorrectlyProperty("Asset"));
        auto& meshes = Meshes.at(assetName);
        auto& textures = Textures.at(assetName);

        for(size_t i = 0; i < meshes.size(); ++i) {
            // Если для этого меша есть своя текстура (по тому же индексу)
            if (i < textures.size()) {
                textures[i].bind(0);
                shader.bindDiffuseTexture(textures[i])
                    .setDiffuseColor(clearClr)
                    .setAmbientColor(clearClr * amb);
            } else {
                // Если текстуры нет, используем цвет детали
                Textures.at("d")[0].bind(0);
                shader.setDiffuseColor(clr)
                    .bindDiffuseTexture(Textures.at("d")[0])
                    .setAmbientColor(clr * amb);
            }
            shader.draw(meshes[i]);
        }
    } else {
        auto& primitives = Meshes.at("Primitives");
        Textures.at("d")[0].bind(0);
        shader
            .bindDiffuseTexture(Textures.at("d")[0])
            .setSpecularColor(Magnum::Color3{0.0f})
            .setDiffuseColor(clr)
            .setAmbientColor(clr * amb)
            .draw(primitives[PrimitiveType >= primitives.size() ? 0 : PrimitiveType]);
    };
};


void drawSky(Instance& Lightning, MeshMap& Meshes, TextureMap& Textures, Magnum::Shaders::Phong& shader, const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    Color4 color = std::get<Color4>(Lightning["SkyColor"]);
    Color4 forGolor = std::get<Color4>(Lightning["FogColor"]);
    float fogStart = std::get<float>(Lightning["FogStart"]);
    float fogEnd = std::get<float>(Lightning["FogEnd"]);
    bool fogEnabled = std::get<bool>(Lightning["FogEnabled"]);
    int time = std::get<int>(Lightning["Time"]);
    brightness = std::get<float>(Lightning["Brightness"]);
    ambientGlobalK = std::get<float>(Lightning["OutdoorAmbient"]);

    // Очистка фона
    Magnum::GL::Renderer::setClearColor({color.r/255.f, color.g/255.f, color.b/255.f, 1.0f});
    Magnum::GL::defaultFramebuffer.clear(Magnum::GL::FramebufferClear::Color | Magnum::GL::FramebufferClear::Depth);
    
    Magnum::Vector3 sunWorldPos{1000.0f, 2000.0f, 1000.0f}; 
    Magnum::Vector3 lightInEyeSpace = view.transformPoint(sunWorldPos);

    // Глобальный мягкий свет, чтобы тени не были черными
    // 0.2f - это 20% яркости, достаточно чтобы видеть грани в тени
    //Magnum::Color4 ambientColor{0.2f * brightness, 0.2f * brightness, 0.2f * brightness, 1.0f};

    shader
        .setLightPositions({ lightInEyeSpace })
        .setLightColors({ 0xffffff_rgbf * brightness })
        //.setAmbientColor(ambientColor) // Устанавливаем один раз здесь!
        .setSpecularColor(Magnum::Color4{0.0f});

    /*if (fogEnabled) {
        shader
            .setFogColor({forGolor.r/255.f, forGolor.g/255.f, forGolor.b/255.f, 1.0f})
            .setFogRange(fogStart, fogEnd);
    } else {
        shader.setFogRange(0, 0);
    }*/
};


void drawScene(Instance& World, MeshMap& Meshes, TextureMap& Textures, Magnum::Shaders::Phong& shader, const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    for (Instance* const child : World.children) {
        if (child->isA("Lightning")) drawSky(*child, Meshes, Textures, shader, view, projection);
        break;
    }
    for (Instance* const child : World.children) {
        if (child->isA("BasePart")) {
            DrawPart(*child, Meshes, Textures, shader, view, projection);
        }
        drawScene(*child, Meshes, Textures, shader, view, projection);
    }
};

void drawRoot(Instance& Root, MeshMap& Meshes, TextureMap& Textures, Magnum::Shaders::Phong& shader, const Magnum::Matrix4& view, const Magnum::Matrix4& projection) {
    for (Instance* const child : Root.children) {
        if (child->isA("Lightning")) {
            drawSky(*child, Meshes, Textures, shader, view, projection);
            break;
        }
    }
    for (Instance* const child : Root.children) {
        if (child->isA("World")) {
            drawScene(*child, Meshes, Textures, shader, view, projection);
            break;
        }
    }
};
