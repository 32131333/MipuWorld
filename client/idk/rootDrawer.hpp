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
std::vector<Instance*> transparency;

static float Brightness;
static float Ambient;
static Vec3 SunDirection;
static Color4 SunColor;
static bool EnableWorldLight;

void setPartDrawState(bool a = false, bool t = false) {
    auto state = BGFX_STATE_WRITE_RGB
                | BGFX_STATE_DEPTH_TEST_LESS;
                //| BGFX_STATE_BLEND_ALPHA;
    if (a) {
        state = state | BGFX_STATE_CULL_CCW;
    } else {
        state = state | BGFX_STATE_CULL_CW;
    }
    if (!t) {
        state |= BGFX_STATE_WRITE_Z;
    } else {
        state |= BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA);
        state |= BGFX_STATE_WRITE_A;
    }
    bgfx::setState(
        state       
    );
}
void DrawPart(Instance* Part, bool t = false, int vid = 0) {
    CFrame cf = std::get<CFrame>(Part->getCorrectlyProperty(PropertyID::CFrame));
    Vec3 scale = std::get<Vec3>(Part->getCorrectlyProperty(PropertyID::Size));
    Color4 color = std::get<Color4>(Part->getCorrectlyProperty(PropertyID::Color));
    int primitiveType = std::get<int>(Part->getCorrectlyProperty(PropertyID::Shape));

    if (color.a < 255 && !t) {
        transparency.push_back(Part);
        return;
    }
    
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

    bgfx::ProgramHandle* shdr;
    if (!t) {
        shdr = &shaderProgram;
    } else {
        shdr = &transparencyProgram;
    }


    if (Part->isA("MeshPart") && Meshes.count(std::get<std::string>(Part->getCorrectlyProperty("Asset")))) {
        std::string assetName = std::get<std::string>(Part->getCorrectlyProperty("Asset"));
        auto& meshes = Meshes.at(assetName);
        for(size_t i = 0; i < meshes.size(); ++i) {
            bgfx::setTransform(glm::value_ptr(m));
            setPartDrawState(false, t);

            meshes[i].draw(s_MeshTexture, u_MeshParams);
            bgfx::submit(vid, *shdr);
        }
    } else {
        bgfx::setTransform(glm::value_ptr(m));
        setPartDrawState(true, t);

        // А вот здесь совсем примитивные (Part и BasePart)
        auto& primitives = Meshes.at("Primitive");
        int i = primitiveType >= primitives.size() ? 0 : primitiveType;
        primitives[i].draw(s_MeshTexture, u_MeshParams);
        
        bgfx::submit(vid, *shdr);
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
                l->absoluteTransform = 
                    std::get<CFrame>(ch->getCorrectlyProperty(PropertyID::CFrame))
                    *
                    std::get<CFrame>(child->getCorrectlyProperty(PropertyID::CFrame))
                    ;
            } else {
                l->absoluteTransform = std::move(std::get<CFrame>(child->getCorrectlyProperty(PropertyID::CFrame)));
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
    transparency.clear();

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
    bgfx::setViewClear(1, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0); 
    bgfx::setViewRect(1, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferNormal,   gBufferTextures[1]);
    bgfx::setTexture(1, s_gBufferDepth,    gBufferTextures[3]);

    // Солнечный цвет
    {
        float lightPos[4] = { 
            SunDirection.x,
            SunDirection.y,
            SunDirection.z,
            EnableWorldLight ? 1.0f : 0.0f
        };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4] = { 
            SunColor.r/255.0f, 
            SunColor.g/255.0f, 
            SunColor.b/255.0f, 
            SunColor.a/255.0f
        };
        
        bgfx::setUniform(u_lightColor, lightColor);
    
        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(1, sunLightProgram);
    }

    // Свет
    
    auto& primitives = Meshes.at("Primitive");
    for (auto* light : lights) {
        Color4 color = std::get<Color4>(light->getCorrectlyProperty(PropertyID::Color));
        float radius = std::get<float>(light->getCorrectlyProperty(PropertyID::Radius));

        // Передаем внутренний и внешний углы для прожектора (если это Spot)
        float innerCutoff = 0.0f;
        float outerCutoff = 0.0f;
        
        // Преобразую в матрицу
        // Тут зависит от радиуса
        // В моем рендере весь размер делился на двое
        CFrame cf = light->absoluteTransform;
        glm::mat4 m = cf.toMat4();
        m = glm::scale(m, glm::vec3(radius, radius, radius));

        float t = 0.0f;
        glm::vec3 r(0.0f, -1.0f, 0.0f); // Направление
        if (light->isA("SpotLight")) {
            t = 1.0f;
            innerCutoff = std::get<float>(light->getCorrectlyProperty(PropertyID::InnerCutoff));
            outerCutoff = std::get<float>(light->getCorrectlyProperty(PropertyID::OuterCutoff));
            //r = cf.rotation;
    
            r.x = m[2][0];
            r.y = m[2][1];
            r.z = m[2][2];
            r = glm::normalize(r);

            glm::mat4 localOffset = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.5f, 0.0f));

            glm::mat4 localRotation = glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

            m = m * localOffset * localRotation;
        }

        bgfx::setTexture(0, s_gBufferNormal,   gBufferTextures[1]);
        bgfx::setTexture(1, s_gBufferDepth,    gBufferTextures[3]);


        bgfx::setTransform(glm::value_ptr(m));

        float lightPos[4] = { cf.position.x, cf.position.y, cf.position.z, 1.0f };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4] = { color.r/255.0f, color.g/255.0f, color.b/255.0f, color.a/255.0f };
        bgfx::setUniform(u_lightColor, lightColor);
    

        float lightRadius[4] = { radius, innerCutoff, outerCutoff, 0.0f };
        bgfx::setUniform(u_lightRadius, lightRadius);

        float lightParams[4] = { r.x, r.y, r.z, t };
        bgfx::setUniform(u_lightParams, lightParams);
    
        bgfx::setState(
            BGFX_STATE_WRITE_RGB
            | BGFX_STATE_BLEND_ADD
            | BGFX_STATE_DEPTH_TEST_LESS
            | BGFX_STATE_CULL_CW
        );
        // Глубина особо не нужна
        //bgfx::setVertexBuffer(0, s_quadVB);
        //bgfx::setIndexBuffer(s_quadIB);

        if (t == 0.0f) {
            primitives[1].set(); // Сфера
        }
        else if (t == 1.0) {
            // Конус не особо исправен, тут нужно нормализовать и всякое
            // Но пока что SpotLight сам по себе не доступен, поэтому пускай так и будет
            // Да, тут нужны ещё правила, но пусть так
            //primitives[4].set(); // Конус
            primitives[0].set(); // Куб
        }

        bgfx::submit(1, lightProgram);
    }

    float lightPos[4] = { 
        SunDirection.x,
        SunDirection.y,
        SunDirection.z,
        EnableWorldLight ? 1.0f : 0.0f
    };
    bgfx::setUniform(u_lightPos, lightPos);

    bgfx::setViewFrameBuffer(2, gBufferTransparency);
    bgfx::setViewRect(2, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    for (auto* t : transparency) {
        DrawPart(t, true, 2);
    }


    // Теперь, когда весь этап рендеринга в 3D окончен, можем идти к более простому этапу пост-ренлеринга
    // Это финальный этап, впринципе
    // Так что там будут все встроенные эффекты
    bgfx::setViewFrameBuffer(3, BGFX_INVALID_HANDLE);
    //bgfx::setViewClear(2, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0); 
    bgfx::setViewRect(3, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferAlbedo,   gBufferTextures[0]);
    bgfx::setTexture(1, s_gBufferNormal,   gBufferTextures[1]);
    bgfx::setTexture(2, s_gBufferMaterial, gBufferTextures[2]);
    bgfx::setTexture(3, s_gBufferDepth,    gBufferTextures[3]);
    bgfx::setTexture(4, s_gBufferLight,    gBufferLightTextures[0]);

    bgfx::setState(BGFX_STATE_WRITE_RGB);
    
    bgfx::setVertexBuffer(0, s_quadVB);
    bgfx::setIndexBuffer(s_quadIB);
    bgfx::submit(3, postProgram);
}