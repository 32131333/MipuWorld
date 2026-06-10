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

std::vector<PointLight*> lights;

static float Brightness;
static float Ambient;

void DrawPart(Instance* Part) {
    CFrame cf = std::get<CFrame>(Part->getCorrectlyProperty("CFrame"));
    Vec3 scale = std::get<Vec3>(Part->getCorrectlyProperty("Size"));
    Color4 color = std::get<Color4>(Part->getCorrectlyProperty("Color"));
    int primitiveType = std::get<int>(Part->getCorrectlyProperty("Shape"));

    glm::mat4 m = cf.toMat4();
    m = glm::scale(m, glm::vec3(scale.x/2, scale.y/2, scale.z/2));

    bgfx::setTransform(glm::value_ptr(m));

    float rawColor[4] = {
        color.r/255.0f,
        color.g/255.0f,
        color.b/255.0f,
        color.a/255.0f
    };
    bgfx::setUniform(u_color, rawColor);



    if (false) {
        // Здесь логика других наследников парта
    } else {
        // А вот здесь совсем примитивные (Part и BasePart)
        auto& primitives = Meshes.at("Primitive");
        int i = primitiveType >= primitives.size() ? 0 : primitiveType;
        primitives[i].draw(0);
    }

    
    bgfx::setState(
      BGFX_STATE_WRITE_RGB
               | BGFX_STATE_WRITE_A
               | BGFX_STATE_WRITE_Z
               | BGFX_STATE_DEPTH_TEST_LESS
               | BGFX_STATE_CULL_CCW
               //| BGFX_STATE_BLEND_ALPHA
    );

    bgfx::submit(0, shaderProgram);
}

void DrawLightning(Instance* Lightning) {
    Color4 color = std::get<Color4>((*Lightning)[PropertyID::SkyColor]);
    Color4 horizonColor = std::get<Color4>((*Lightning)[PropertyID::HorizonColor]);
    Color4 fogGolor = std::get<Color4>((*Lightning)[PropertyID::FogColor]);
    float fogStart = std::get<float>((*Lightning)[PropertyID::FogStart]);
    float fogEnd = std::get<float>((*Lightning)[PropertyID::FogEnd]);
    bool fogEnabled = std::get<bool>((*Lightning)[PropertyID::FogEnabled]);
    int time = std::get<int>(Lightning->getCorrectlyProperty(PropertyID::Time));
    Brightness = std::get<float>(Lightning->getCorrectlyProperty(PropertyID::Brightness));
    Ambient = std::get<float>(Lightning->getCorrectlyProperty(PropertyID::OutdoorAmbient));

    float normalizedTime = static_cast<float>(time) / 86400.0f;

    Vec3 l = lightDir(normalizedTime, 0);
    
    /*const bgfx::Memory* memLightDir = bgfx::alloc(sizeof(float) * 3);
    float* lightDirection = reinterpret_cast<float*>(memLightDir->data);
    lightDirection[0] = l.x;
    lightDirection[1] = l.y;
    lightDirection[2] = l.z;
    bgfx::setUniform(u_lightDir, memLightDir->data);*/
    float brightnessData[4] = { Brightness, 0.0f, 0.0f, 0.0f };
    float ambientData[4]    = { Ambient, 0.0f, 0.0f, 0.0f };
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
        if (child->isA("PointLight")) {
            auto* l = static_cast<PointLight*>(child);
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

    
    bgfx::setViewFrameBuffer(1, BGFX_INVALID_HANDLE);
    bgfx::setViewClear(1, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0); 
    bgfx::setViewRect(1, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferAlbedo, gBufferTextures[0]);
    bgfx::setTexture(1, s_gBufferNormal, gBufferTextures[1]);
    bgfx::setTexture(2, s_gBufferDepth,  gBufferTextures[2]);


    // Только для PointLight
    if (lights.empty()) {
        float lightPos[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        bgfx::setUniform(u_lightColor, lightColor);
        
        float lightRadius[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        bgfx::setUniform(u_lightRadius, lightRadius);

        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
    
        bgfx::submit(1, lightProgram);
    }

    for (auto* light : lights) {
        bgfx::setTexture(0, s_gBufferAlbedo, gBufferTextures[0]);
        bgfx::setTexture(1, s_gBufferNormal, gBufferTextures[1]);
        bgfx::setTexture(2, s_gBufferDepth,  gBufferTextures[2]);

        Vec3 pos = light->absolutePosition;
        Color4 color = std::get<Color4>(light->getCorrectlyProperty(PropertyID::Color));
        float radius = std::get<float>(light->getCorrectlyProperty(PropertyID::Radius));

        float lightPos[4] = { pos.x, pos.y, pos.z, 1.0f };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4] = { color.r/255.0f, color.g/255.0f, color.b/255.0f, 1.0f };
        bgfx::setUniform(u_lightColor, lightColor);
        
        float lightRadius[4] = { radius, 0.0f, 0.0f, 0.0f };
        bgfx::setUniform(u_lightRadius, lightRadius);

        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
    
        bgfx::submit(1, lightProgram);
    }
}