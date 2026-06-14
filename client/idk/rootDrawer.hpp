#pragma once

#include <vector>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/euler_angles.hpp>

#include "shaderloader.hpp"
#include "values.hpp"
#include "some.hpp"

#include "../../engine/utils/lightDir.hpp"

#include "../../engine/instance/Instance.hpp"
#include "../../engine/instance/light/BaseLight.hpp"
#include "../../engine/structures/color.hpp"
#include "../../engine/structures/coords.hpp"

extern MeshMap Meshes; 
extern bgfx::ProgramHandle shaderProgram;
extern bgfx::ProgramHandle lightProgram;

extern bgfx::VertexBufferHandle s_quadVB;
extern bgfx::IndexBufferHandle s_quadIB;

extern int drawableWidth, drawableHeight;

std::vector<BaseLight*> lights;

static float Brightness;
static float Ambient;
static Vec3 SunDirection;
static Color4 SunColor;
static bool EnableWorldLight;

void setPartDrawState(bool a = false) {
    auto state = BGFX_STATE_WRITE_RGB
               | BGFX_STATE_WRITE_A
               | BGFX_STATE_WRITE_Z
               | BGFX_STATE_DEPTH_TEST_LESS;
               //| BGFX_STATE_BLEND_ALPHA;
    if (a) {
        state = state | BGFX_STATE_CULL_CCW;
    } else {
        state = state | BGFX_STATE_CULL_CW;
    }
    bgfx::setState(
        state       
    );
}
void DrawPart(Instance* Part) {
    CFrame cf = std::get<CFrame>(Part->getCorrectlyProperty(PropertyID::CFrame));
    Vec3 scale = std::get<Vec3>(Part->getCorrectlyProperty(PropertyID::Size));
    Color4 color = std::get<Color4>(Part->getCorrectlyProperty(PropertyID::Color));
    int primitiveType = std::get<int>(Part->getCorrectlyProperty(PropertyID::Shape));
    
    // Материал
    float Emissive = std::get<float>(Part->getCorrectlyProperty(PropertyID::Emissive));

    glm::mat4 m = cf.toMat4();
    m = glm::scale(m, glm::vec3(scale.x/2, scale.y/2, scale.z/2));

    float rawColor[4] = {
        color.r/255.0f,
        color.g/255.0f,
        color.b/255.0f,
        color.a/255.0f
    };
    bgfx::setUniform(u_color, rawColor);

    float materialData[4] = {
        Emissive, 0.0f, 0.0f, 0.0f
    };
    bgfx::setUniform(u_Material, materialData);



    if (Part->isA("MeshPart") && Meshes.count(std::get<std::string>(Part->getCorrectlyProperty("Asset")))) {
        std::string assetName = std::get<std::string>(Part->getCorrectlyProperty("Asset"));
        auto& meshes = Meshes.at(assetName);
        for(size_t i = 0; i < meshes.size(); ++i) {
            bgfx::setTransform(glm::value_ptr(m));
            setPartDrawState();

            meshes[i].draw(0, s_MeshTexture, u_MeshParams);
            bgfx::submit(0, shaderProgram);
        }
    } else {
        bgfx::setTransform(glm::value_ptr(m));
        setPartDrawState(true);

        // А вот здесь совсем примитивные (Part и BasePart)
        auto& primitives = Meshes.at("Primitive");
        int i = primitiveType >= primitives.size() ? 0 : primitiveType;
        primitives[i].draw(0, s_MeshTexture, u_MeshParams);
        
        bgfx::submit(0, shaderProgram);
    }
}

void DrawLightning(Instance* Lightning) {
    Color4 color = std::get<Color4>((*Lightning)[PropertyID::SkyColor]);
    Color4 horizonColor = std::get<Color4>((*Lightning)[PropertyID::HorizonColor]);
    Color4 fogGolor = std::get<Color4>((*Lightning)[PropertyID::FogColor]);
    float fogStart = std::get<float>((*Lightning)[PropertyID::FogStart]);
    float fogEnd = std::get<float>((*Lightning)[PropertyID::FogEnd]);
    bool fogEnabled = std::get<bool>((*Lightning)[PropertyID::FogEnabled]);
    float time = std::get<float>(Lightning->getCorrectlyProperty(PropertyID::Time));
    Brightness = std::get<float>(Lightning->getCorrectlyProperty(PropertyID::Brightness));
    Ambient = std::get<float>(Lightning->getCorrectlyProperty(PropertyID::OutdoorAmbient));
    EnableWorldLight = std::get<bool>(Lightning->getCorrectlyProperty(PropertyID::EnableWorldLight));
    SunColor = std::get<Color4>(Lightning->getCorrectlyProperty(PropertyID::WorldLightColor));
    int WorldLightHeadingDegrees = std::get<int>(Lightning->getCorrectlyProperty(PropertyID::WorldLightHeadingDegrees));
    bool AmbientOcclusion = std::get<bool>((*Lightning)[PropertyID::AmbientOcclusion]);

    SunDirection = lightDir(time, WorldLightHeadingDegrees);
    
    float brightnessData[4] = { Brightness, 0.0f, 0.0f, 0.0f };
    float ambientData[4]    = {
        Ambient, 
        AmbientOcclusion ? 1.0f : 0.0f,
        0.0f, 0.0f
    };
    float skyColorData[4] = { 
        color.r/255.0f,
        color.g/255.0f,
        color.b/255.0f,
        color.a/255.0f
    };
    float horizonColorData[4] = {
        horizonColor.r/255.0f,
        horizonColor.g/255.0f,
        horizonColor.b/255.0f,
        horizonColor.a/255.0f
    };
    float fogData[4] = {
        fogEnabled ? 1.0f : 0.0f,
        fogStart, fogEnd, 0.0
    };
    float fogColorData[4] = {
        fogGolor.r/255.0f,
        fogGolor.g/255.0f,
        fogGolor.b/255.0f,
        fogGolor.a/255.0f
    };
    
    bgfx::setUniform(u_Brightness, brightnessData);
    bgfx::setUniform(u_Ambient, ambientData);
    bgfx::setUniform(u_SkyColor, skyColorData);
    bgfx::setUniform(u_SkyHorizonColor, horizonColorData);
    bgfx::setUniform(u_FogData, fogData);
    bgfx::setUniform(u_FogColor, fogColorData);
}

void DrawWorld(Instance* World, Instance* ch = nullptr) {
    for (auto* child : World->children) {
        Instance* _ch = nullptr;
        if (child->isA("BasePart")) {
            DrawPart(child);
            _ch = child;
        };
        if (child->isA("BaseLight")) {
            auto* l = static_cast<BaseLight*>(child);
            if (ch != nullptr) {
                l->absolutePosition = 
                    (
                        std::get<CFrame>(ch->getCorrectlyProperty(PropertyID::CFrame))
                        *
                        std::get<Vec3>(child->getCorrectlyProperty(PropertyID::Position))
                    ).position
                    ;
            } else {
                l->absolutePosition = std::move(std::get<Vec3>(child->getCorrectlyProperty(PropertyID::Position)));
            }
            lights.push_back(l);
        }
        DrawWorld(child, _ch);
    }
}

void drawRoot(Instance* Root) {
    float screenSizeData[4] = {
        float(drawableWidth),
        float(drawableHeight),
        0.0f, 0.0f
    };

    bgfx::setUniform(u_ScreenSize, screenSizeData);
    lights.clear();

    bgfx::setViewFrameBuffer(0, gBuffer);
    bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0);
    bgfx::setViewRect(0, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));


    for (auto* child : Root->children) {
        if (child->isA("Lightning")) {
            DrawLightning(child);
            break;
        }
    }
    for (auto* child : Root->children) {
        if (child->isA("World")) {
            DrawWorld(child);
            break;
        };
    }

    
    bgfx::setViewFrameBuffer(1, gBufferLight);
    bgfx::setViewClear(1, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0); 
    bgfx::setViewRect(1, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferAlbedo,   gBufferTextures[0]);
    bgfx::setTexture(1, s_gBufferNormal,   gBufferTextures[1]);
    bgfx::setTexture(2, s_gBufferMaterial, gBufferTextures[2]);
    bgfx::setTexture(3, s_gBufferDepth,    gBufferTextures[3]);

    // Солнечный цвет
    {
        float lightPos[4] = { 
            SunDirection.x,
            SunDirection.y,
            SunDirection.z,
            1.0f
        };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4] = { 
            SunColor.r/255.0f, 
            SunColor.g/255.0f, 
            SunColor.b/255.0f, 
            SunColor.a/255.0f
        };
        
        bgfx::setUniform(u_lightColor, lightColor);
        
        float lightRadius[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        bgfx::setUniform(u_lightRadius, lightRadius);

        float lightParams[4] = { EnableWorldLight ? 1.0f : 0.0f, 0.0f, 0.0f, 1.0f };
        bgfx::setUniform(u_lightParams, lightParams);
    
        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(1, lightProgram);
    }

    // Свет
    for (auto* light : lights) {
        float t = 0.0f;
        Vec3 r{0.0f, 0.0f, 0.0f}; // Направление
        /*if (light->isA("DirectionLight")) {
            t = 1.0;
            r = std::get<Rotation>(
                light->getCorrectlyProperty()
            );
        }
        Похоже, оно требует изменение некоторого кода
        */

        bgfx::setTexture(0, s_gBufferAlbedo,   gBufferTextures[0]);
        bgfx::setTexture(1, s_gBufferNormal,   gBufferTextures[1]);
        bgfx::setTexture(2, s_gBufferMaterial, gBufferTextures[2]);
        bgfx::setTexture(3, s_gBufferDepth,    gBufferTextures[3]);

        Vec3 pos = light->absolutePosition;
        Color4 color = std::get<Color4>(light->getCorrectlyProperty(PropertyID::Color));
        float radius = std::get<float>(light->getCorrectlyProperty(PropertyID::Radius));

        float lightPos[4] = { pos.x, pos.y, pos.z, 1.0f };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4] = { color.r/255.0f, color.g/255.0f, color.b/255.0f, color.a/255.0f };
        bgfx::setUniform(u_lightColor, lightColor);
        
        float lightRadius[4] = { radius, 0.0f, 0.0f, 0.0f };
        bgfx::setUniform(u_lightRadius, lightRadius);

        float lightParams[4] = { r.x, r.y, r.z, t };
        bgfx::setUniform(u_lightParams, lightParams);
    
        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(1, lightProgram);
    }



    // Теперь, когда весь этап рендеринга в 3D окончен, можем идти к более простому этапу пост-ренлеринга
    // Это финальный этап, впринципе
    // Так что там будут все встроенные эффекты
    bgfx::setViewFrameBuffer(2, BGFX_INVALID_HANDLE);
    //bgfx::setViewClear(2, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0); 
    bgfx::setViewRect(2, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferAlbedo,   gBufferLightTextures[0]);
    bgfx::setTexture(1, s_gBufferNormal,   gBufferTextures[1]);
    bgfx::setTexture(2, s_gBufferMaterial, gBufferTextures[2]);
    bgfx::setTexture(3, s_gBufferDepth,    gBufferTextures[3]);

    bgfx::setState(BGFX_STATE_WRITE_RGB);
    
    bgfx::setVertexBuffer(0, s_quadVB);
    bgfx::setIndexBuffer(s_quadIB);
    bgfx::submit(2, postProgram);
}