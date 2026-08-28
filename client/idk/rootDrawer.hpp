#pragma once

#include <vector>
#include <set>
#include <map>
#include <algorithm>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/euler_angles.hpp>

#include "shaderloader.hpp"
#include "values.hpp"
#include "BoneMap.hpp"
#include "some.hpp"

#include "../../engine/utils/lightDir.hpp"
#include "../../engine/utils/packFloats.hpp"

#include "../../engine/instance/Instance.hpp"
#include "../../engine/instance/light/BaseLight.hpp"
#include "../../engine/structures/color.hpp"
#include "../../engine/structures/coords.hpp"

extern MeshMap Meshes;
extern ImportedModelsMap ImportedModels;


extern bgfx::ProgramHandle shaderProgram;
extern bgfx::ProgramHandle lightProgram;
extern bgfx::ProgramHandle postProgram;
extern bgfx::ProgramHandle transparencyProgram;
extern bgfx::ProgramHandle shadowMapProgram;

extern bgfx::UniformHandle s_BoneInstancingMatricesMap;

extern bgfx::VertexBufferHandle s_quadVB;
extern bgfx::IndexBufferHandle s_quadIB;

extern int drawableWidth, drawableHeight;
extern bool isInstancingSupported;

std::vector<BaseLight*> lights;
std::vector<Instance*> transparency;

static float Brightness;
static float Ambient;
static Vec3 SunDirection;
static Color4 SunColor;
static bool EnableWorldLight;
static bool ShadowsEnabled;


struct InstanceInfo {
    float transform[16];
    float color[4];
};
std::unordered_map<Mesh*, std::vector<Instance*>> Instancing;
std::unordered_map<Mesh*, std::vector<Instance*>> TInstancing;
//std::unordered_map<Instance*, glm::mat4> cachedWorldTransformByInstances;
std::unordered_map<Mesh*, ImportedToMipuWorldModel*> ModelByMeshes;

void setPartDrawState(bool a = false, bool t = false, bool deepthOnly = false) {
    if (deepthOnly) {
        auto ddd = BGFX_STATE_DEPTH_TEST_LESS | BGFX_STATE_WRITE_Z;
        if (a) {
            ddd |= BGFX_STATE_CULL_CCW;
        } else {
            ddd |= BGFX_STATE_CULL_CW;
        }
        bgfx::setState(
            ddd
        );
        return;
    }
    
    auto state = BGFX_STATE_WRITE_RGB
                | BGFX_STATE_DEPTH_TEST_LESS
                | BGFX_STATE_WRITE_A;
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
    }
    bgfx::setState(
        state       
    );
}
void DrawPart(Instance* Part, bool t = false, int vid = 0, bgfx::ProgramHandle* shdrPtr = nullptr, bool d = false) {
    Transformable* TransformablePart = static_cast<Transformable*>(Part);

    //CFrame cf = std::get<CFrame>(Part->getCorrectlyProperty(PropertyID::CFrame));
    //Vec3 scale = std::get<Vec3>(Part->getCorrectlyProperty(PropertyID::Size));
    Color4 color = std::get<Color4>(Part->getCorrectlyProperty(PropertyID::Color));
    int primitiveType = std::get<int>(Part->getCorrectlyProperty(PropertyID::Shape));

    if (color.transparent() && !t) {
        if (!shdrPtr) transparency.push_back(Part);
        return;
    }
    
    //Материал
    float Emissive = std::get<float>(Part->getCorrectlyProperty(PropertyID::Emissive));
    float Specular = std::get<float>(Part->getCorrectlyProperty(PropertyID::Specular));
    float Roughness = std::get<float>(Part->getCorrectlyProperty(PropertyID::Roughness));
    float Metalness = std::get<float>(Part->getCorrectlyProperty(PropertyID::Metalness));

    /*glm::mat4 m = cf.toMat4();
    m = glm::scale(m, glm::vec3(scale.x/2, scale.y/2, scale.z/2));*/

    float rawColor[4];
    color.copy(rawColor);
    // Функция автоматически перенесёт цвета в массив

    bgfx::setUniform(u_color, rawColor);

    float materialData[4] = {
        Emissive, Roughness, Specular, Metalness
    };
    bgfx::setUniform(u_Material, materialData);

    bgfx::ProgramHandle* shdr = shdrPtr;
    if (!shdr) {
        if (!t) {
            shdr = &shaderProgram;
        } else {
            shdr = &transparencyProgram;
        }
    }


    if (Part->isA("MeshPart") && ImportedModels.count(std::get<std::string>(Part->getCorrectlyProperty(PropertyID::Asset)))) {
        std::string assetName = std::get<std::string>(Part->getCorrectlyProperty(PropertyID::Asset));
        auto& mdl = ImportedModels.at(assetName);
        auto& meshes = mdl.meshes;
        for(size_t i = 0; i < meshes.size(); ++i) {
            bgfx::setTransform(glm::value_ptr(TransformablePart->getMatrix()));
            setPartDrawState(false, t, d);

            meshes[i].set(true, false); // Скиннинг потом
            bgfx::submit(vid, *shdr);
        }
    } else {
        bgfx::setTransform(glm::value_ptr(TransformablePart->getMatrix()));
        setPartDrawState(true, t, d);

        // А вот здесь совсем примитивные (Part и BasePart)
        auto& primitives = Meshes.at("Primitive");
        int i = primitiveType >= primitives.size() ? 0 : primitiveType;
        primitives[i].set(true, false);
        
        bgfx::submit(vid, *shdr);
    }
}

void InstancePart(Instance* Part) {
    std::vector<Mesh*> usingMeshes;
    Color4 color = std::get<Color4>(Part->getCorrectlyProperty(PropertyID::Color));

    bool t = color.transparent();

    //cachedWorldTransformByInstances
    /*CFrame cf = std::get<CFrame>(Part->getCorrectlyProperty(PropertyID::CFrame));
    Vec3 scale = std::get<Vec3>(Part->getCorrectlyProperty(PropertyID::Size));
            
    glm::mat4 matrix = cf.toMat4(); 
    matrix = glm::scale(matrix, glm::vec3(scale.x / 2.0f, scale.y / 2.0f, scale.z / 2.0f));*/
    //cachedWorldTransformByInstances.insert({Part, matrix});
    
    if (Part->isA("MeshPart") && ImportedModels.count(std::get<std::string>(Part->getCorrectlyProperty(PropertyID::Asset)))) {
        std::string assetName = std::get<std::string>(Part->getCorrectlyProperty(PropertyID::Asset));
        auto& mdl = ImportedModels.at(assetName);
        auto& meshes = mdl.meshes;
        for(size_t i = 0; i < meshes.size(); ++i) {
            auto* ptr = &meshes[i];
            ModelByMeshes[ptr] = &mdl;
            usingMeshes.push_back(ptr);
        }
    } else {
        int primitiveType = std::get<int>(Part->getCorrectlyProperty(PropertyID::Shape));
        
        auto& primitives = Meshes.at("Primitive");
        int i = primitiveType >= primitives.size() ? 0 : primitiveType;

        usingMeshes.push_back(&primitives[i]);
    }

    // Вторая фаза
    for (auto* mesh : usingMeshes) {
        if (!t) { Instancing[mesh].push_back(Part); }
        else TInstancing[mesh].push_back(Part);
    }
}




/*

САМАЯ ГОРЯЧАЧ ТОЧКА ЦИКЛА (тика)
ЭТА ФУНКЦИЯ ВЫЗЫВАЕТ НУ ОЧЕНЬ НИЗКУЮ ПРОИЗВОДИТЕЛЬНОСТЬ

*/
glm::mat4 getTrasnform(Instance* i) {
    Transformable* TransformableInstance = static_cast<Transformable*>(i);
    return TransformableInstance->getMatrix();

    // Transformable сам кеширует матрицу или пересоздаёт его
}

void generateBoneMapForInstancing(bool t) {
    auto& CurrentInstancing = t ? TInstancing : Instancing;

    for (const auto& [m, Instances] : CurrentInstancing) {
        if (!m->hasSkinning || Instances.empty()) continue;

        auto it = ModelByMeshes.find(m);
        if (it == ModelByMeshes.end()) continue;

        auto* mdl = it->second;
        if (m->skinIndex >= static_cast<int>(mdl->skeletons.size())) continue;

        const auto& skeleton = mdl->skeletons.at(m->skinIndex);
        const size_t numBones = skeleton.bones.size();
        if (numBones == 0) continue;

        const size_t numInstances = Instances.size();
        const auto& entity = BoneMap::getMap(m, numBones, numInstances);
        
        // Выделение памяти bgfx
        const bgfx::Memory* mem = bgfx::alloc(entity.width * entity.height * 4 * sizeof(float));
        glm::mat4* boneDataMemory = reinterpret_cast<glm::mat4*>(mem->data);

        const glm::mat4 invMeshTransform = glm::inverse(m->globalTransform);

        // Параллельный проход по инстансам
        #pragma omp parallel for if(numInstances > 4) schedule(static)
        for (int instIdx = 0; instIdx < static_cast<int>(numInstances); ++instIdx) {
            MeshPart* mp = static_cast<MeshPart*>(Instances[instIdx]);
            const auto& InstanceIndices = mp->InstancesByIndices;
            const size_t instanceIndicesSize = InstanceIndices.size();

            // Локальный буфер матриц текущего инстанса для костей скелета
            //std::vector<glm::mat4> instanceTransforms(numBones);
            glm::mat4 instanceTransforms[numBones];
            
            // Указатель на начало блока памяти текущего инстанса
            glm::mat4* instanceOut = boneDataMemory + (instIdx * numBones);

            for (size_t boneID = 0; boneID < numBones; ++boneID) {
                const auto& bone = skeleton.bones[boneID];

                // 1. Получение локальной трансформации
                Instance* boneInstance = (boneID < instanceIndicesSize) ? InstanceIndices[boneID] : nullptr;
                
                // Примечание: getTrasnform НЕ должен пересчитывать T*R*S каждый раз!
                const glm::mat4 localMat = (boneInstance != nullptr) 
                    ? getTrasnform(boneInstance) 
                    : bone.localTransform;

                // 2. Расчет глобальной трансформации кости в пространстве меша
                if (bone.parentIndex >= 0 && bone.parentIndex < static_cast<int>(numBones)) {
                    instanceTransforms[boneID] = instanceTransforms[bone.parentIndex] * localMat;
                } else {
                    // Переносим инвертированный трансформ меша прямо в корень скелета,
                    // экономим 1 умножение матрицы 4x4 для ВСЕХ дочерних костей
                    instanceTransforms[boneID] = invMeshTransform * localMat;
                }

                // 3. Вычисление итоговой матрицы скининга и прямая запись в буфер bgfx
                instanceOut[boneID] = instanceTransforms[boneID] * bone.invBindMatrix;
            }
        }

        bgfx::updateTexture2D(entity.texture, 0, 0, 0, 0, entity.width, entity.height, mem);
    }
}
bgfx::TextureHandle* getBoneMapForInstancing(Mesh* whoami) {
    // Для вызова после сбора инстансинга, например, для привязки к юниформе

    auto it = BoneMap::BoneMeshMap.find(whoami);
    if (it != BoneMap::BoneMeshMap.end()) {
        return &it->second.texture;
    }
    return nullptr;
}

void DrawInstancing(Mesh* m, bool t, int vid = 0, bgfx::ProgramHandle* shdrPtr = nullptr, bool d = false) {
    auto& CurrentInstancing = t ? TInstancing : Instancing;
    if (!CurrentInstancing.count(m)) return;
    const uint32_t MAX_BATCH_SIZE = 16384;

    const auto& instances = CurrentInstancing.at(m);

    // Вот тут проблема: кастомные меши и примитивы имеют разные направления (CW, CCW)
    //bool p = Meshes.at("Primitive").count(m) != 0; // std::vector поддерживает? Судя по всему, нет
    const auto& primitives = Meshes.at("Primitive");
    // Ищем, принадлежит ли текущий меш к примитивам (сравниваем адреса)
    bool isPrimitive = std::any_of(primitives.begin(), primitives.end(), [m](const Mesh& prim) {
        return &prim == m;
    });

    setPartDrawState(isPrimitive, t, d);

    bgfx::ProgramHandle* shdr = shdrPtr;
    if (!shdr) {
        if (!t) {
            shdr = &shaderProgram;
        } else {
            shdr = &transparencyProgram;
        }
    } // Я не знаю, копирует ли создание новой переменной, поэтому укажу адрес

    uint32_t size = static_cast<uint32_t>(instances.size());

    uint32_t processed = 0;

    
    // Карта костей(если присутствует)
    // а есть ли скиннинг у модели, это будет автоматически указано в Mesh::set
    auto* boneMapSampler = getBoneMapForInstancing(m);
    if (boneMapSampler) bgfx::setTexture(4, s_BoneInstancingMatricesMap, *boneMapSampler);

    while (processed < size) {
        uint32_t currentBatchSize = std::min(MAX_BATCH_SIZE, size - processed);

        bgfx::InstanceDataBuffer idb;
        bgfx::allocInstanceDataBuffer(&idb, currentBatchSize, sizeof(InstanceInfo));
        InstanceInfo* inst = (InstanceInfo*)idb.data;

        for (uint32_t i = 0; i < currentBatchSize; ++i) {
            Instance* Part = instances[processed + i];
            Transformable* TransformablePart = static_cast<Transformable*>(Part);

            Color4 color = std::get<Color4>(Part->getCorrectlyProperty(PropertyID::Color));

            //Материал
            float Emissive = std::get<float>(Part->getCorrectlyProperty(PropertyID::Emissive));
            float Specular = std::get<float>(Part->getCorrectlyProperty(PropertyID::Specular));
            float Roughness = std::get<float>(Part->getCorrectlyProperty(PropertyID::Roughness));
            float Metalness = std::get<float>(Part->getCorrectlyProperty(PropertyID::Metalness));
            
            // Т.к. матрица генерируется один-два раза в геометрическом проходе, а также используется
            // для генерации карты костей, я буду кешировать
            //glm::mat4& matrix = cachedWorldTransformByInstances[Part];
            
            /*CFrame cf = std::get<CFrame>(Part->getCorrectlyProperty(PropertyID::CFrame));
            Vec3 scale = std::get<Vec3>(Part->getCorrectlyProperty(PropertyID::Size));
            
            glm::mat4 matrix = cf.toMat4(); 
            matrix = glm::scale(matrix, glm::vec3(scale.x / 2.0f, scale.y / 2.0f, scale.z / 2.0f));*/
            
            std::memcpy(inst[i].transform, glm::value_ptr(TransformablePart->getMatrix()), sizeof(float) * 16);



            // Цвет. Просто копирование
            color.copy(inst[i].color);


            inst[i].transform[3]  = Emissive;  // i_data0.w
            inst[i].transform[7]  = Roughness; // i_data1.w
            inst[i].transform[11] = Specular;  // i_data2.w
            inst[i].transform[15] = Metalness; // i_data3.w
        }

        m->set(true, boneMapSampler != nullptr);

        bgfx::setInstanceDataBuffer(&idb);

        bgfx::submit(vid, *shdr);
        
        processed += currentBatchSize;
    }
}


void DrawLighting(Instance* Lighting) {
    Color4 color = std::get<Color4>((*Lighting)[PropertyID::SkyColor]);
    Color4 horizonColor = std::get<Color4>((*Lighting)[PropertyID::HorizonColor]);
    Color4 fogGolor = std::get<Color4>((*Lighting)[PropertyID::FogColor]);
    float fogStart = std::get<float>((*Lighting)[PropertyID::FogStart]);
    float fogEnd = std::get<float>((*Lighting)[PropertyID::FogEnd]);
    bool fogEnabled = std::get<bool>((*Lighting)[PropertyID::FogEnabled]);
    float time = std::get<float>(Lighting->getCorrectlyProperty(PropertyID::Time));
    Brightness = std::get<float>(Lighting->getCorrectlyProperty(PropertyID::Brightness));
    Ambient = std::get<float>(Lighting->getCorrectlyProperty(PropertyID::OutdoorAmbient));
    EnableWorldLight = std::get<bool>(Lighting->getCorrectlyProperty(PropertyID::EnableWorldLight));
    SunColor = std::get<Color4>(Lighting->getCorrectlyProperty(PropertyID::WorldLightColor));
    int WorldLightHeadingDegrees = std::get<int>(Lighting->getCorrectlyProperty(PropertyID::WorldLightHeadingDegrees));
    bool AmbientOcclusion = std::get<bool>((*Lighting)[PropertyID::AmbientOcclusion]);
    bool DayCycle = std::get<bool>((*Lighting)[PropertyID::DayCycle]);
    bool SunEnabled = std::get<bool>((*Lighting)[PropertyID::SunEnabled]);
    Color4 MorningOrMidnightHorizonColor = std::get<Color4>((*Lighting)[PropertyID::MorningOrMidnightHorizonColor]);
    ShadowsEnabled = std::get<bool>((*Lighting)[PropertyID::Shadows]);

    SunDirection = lightDir(time, WorldLightHeadingDegrees);
    
    float brightnessData[4] = { 
        Brightness,
        DayCycle ? 1.0f : 0.0f,
        SunEnabled ? 1.0f : 0.0f,
        ShadowsEnabled ? 1.0f : 0.0f 
    };
    float ambientData[4]    = {
        Ambient, 
        AmbientOcclusion ? 1.0f : 0.0f,
        0.0f, 0.0f
    };
    float fogData[4] = {
        fogEnabled ? 1.0f : 0.0f,
        fogStart, fogEnd, 0.0
    };


    
    float skyColorData[4];
    float horizonColorData[4];
    float horizon1ColorData[4];
    float fogColorData[4];

    color.copy(skyColorData);
    horizonColor.copy(horizonColorData);
    MorningOrMidnightHorizonColor.copy(horizon1ColorData);
    fogGolor.copy(fogColorData);
    
    
    bgfx::setUniform(u_Brightness, brightnessData);
    bgfx::setUniform(u_Ambient, ambientData);
    bgfx::setUniform(u_SkyColor, skyColorData);
    bgfx::setUniform(u_SkyHorizonColor, horizonColorData);
    bgfx::setUniform(u_morningMidnightCol, horizon1ColorData);
    bgfx::setUniform(u_FogData, fogData);
    bgfx::setUniform(u_FogColor, fogColorData);
}

void DrawWorld(Instance* World, Instance* ch = nullptr, int vid = 0, bgfx::ProgramHandle* shdrPtr = nullptr, bool d = false) {
    for (auto* child : World->children) {
        Instance* _ch = nullptr;
        if (child->isA("BasePart")) {
            if (!isInstancingSupported) {
                DrawPart(child, false, vid, shdrPtr, d);
            } else {
                InstancePart(child);
            }
            _ch = child;
        };

        if (isInstancingSupported) {
            generateBoneMapForInstancing(false);
            generateBoneMapForInstancing(true);
        }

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

void drawRoot(Instance* Root, PlayerCamera* Camera) {
    // Преобразуем в данные glm::mat4(вроде матрица4 из opengl math для bgfx)
    
    // Достаем свойства из камеры
    CFrame CameraCF = std::get<CFrame>(Camera->getCorrectlyProperty(PropertyID::CFrame));
    PlayerCameraMode CameraMode = (PlayerCameraMode)std::get<int>(Camera->getCorrectlyProperty(PropertyID::Mode));
    float CameraFOV = std::get<float>(Camera->getCorrectlyProperty(PropertyID::FOV));

    glm::mat4 CameraMatrix = Camera->getMatrix();

    // Если тип камеры - орбитальная. Конечно лучше отказаться от этого варианта, и обновлять позиции глубоко в дереве, но прочем ладно
    if (CameraMode == PlayerCameraMode::Orbital) {
        Instance* target = static_cast<Transformable*>(Camera->getPinnedTo());
        if (target) {
            auto c = std::get<CFrame>(target->getCorrectlyProperty("CFrame"));
            auto a = CFrame{c.position};

            CameraMatrix = a.toMat4() * CameraMatrix;


            /*CameraCF.position = Vec3{
                CameraCF.position.x + c.position.x,
                CameraCF.position.y + c.position.y,
                CameraCF.position.z + c.position.z
            };*/
        }
    }


    glm::mat4 CameraViewMatrix = glm::inverse(CameraMatrix);

    glm::mat4 CameraProjMatrix = glm::perspective(
        glm::radians(CameraFOV),
        (float)drawableWidth / drawableHeight,
        0.1f, 3500.0f // Что они значат?
        // Окей, это нижняя и дальняя плоскость
    );

    bgfx::setViewTransform(0, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
    bgfx::setViewTransform(2, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
    bgfx::setViewTransform(3, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
    bgfx::setViewTransform(4, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
        
    bgfx::touch(0);
    bgfx::touch(2);
    bgfx::touch(3);
    bgfx::touch(4);

    float screenSizeData[4] = {
        float(drawableWidth),
        float(drawableHeight),
        isInstancingSupported ? 1.0f : 0.0f,
        0.0f
    };

    bgfx::setUniform(u_ScreenSize, screenSizeData);

    lights.clear();
    transparency.clear();

    for (auto& [mesh, instanceVector] : Instancing) {
        instanceVector.clear(); 
    }
    for (auto& [mesh, instanceVector] : TInstancing) {
        instanceVector.clear();
    }
    
    //cachedWorldTransformByInstances.clear();
    ModelByMeshes.clear();

    bgfx::setViewFrameBuffer(0, gBuffer);
    bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0);
    bgfx::setViewRect(0, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    // Всё, что нужно достать из Root
    Instance* Lighting;
    Instance* World;

    // Ищем
    for (auto* child : Root->children) {
        if (child->isA("Lighting")) {
            Lighting = child;
        }
        if (child->isA("World")) {
            World = child;
        };
    }

    // Создаем параметры, рисуем
    DrawLighting(Lighting);
    DrawWorld(World, nullptr, 0);
    
    if (isInstancingSupported) {
        for (auto& [mesh, instanceVector] : Instancing) {
            DrawInstancing(mesh, false, 0);
        }
    }


    // Теневая карта
    if (ShadowsEnabled) {
        // Увеличьте радиус охвата, если вам нужны более длинные тени от далеких объектов (например, 50-80)
        float shadowAreaSize = 250.0f;       
        float shadowMapResolution = 2048.0f;

        glm::vec3 sdir = glm::vec3(SunDirection.x, SunDirection.y, SunDirection.z); 
        glm::vec3 playerPos = glm::vec3(CameraCF.position.x, CameraCF.position.y, CameraCF.position.z);

        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
        if (std::abs(sdir.y) > 0.99f) { 
            up = glm::vec3(0.0f, 0.0f, 1.0f); 
        }

        glm::mat4 lightRotationView = glm::lookAt(sdir, glm::vec3(0.0f), up);
        glm::vec4 playerLightSpace = lightRotationView * glm::vec4(playerPos, 1.0f);
    
        float texelSize = (shadowAreaSize * 2.0f) / shadowMapResolution;
        playerLightSpace.x = std::floor(playerLightSpace.x / texelSize) * texelSize;
        playerLightSpace.y = std::floor(playerLightSpace.y / texelSize) * texelSize;

        glm::mat4 invLightRotationView = glm::inverse(lightRotationView);
        glm::vec3 snappedPlayerPos = glm::vec3(invLightRotationView * playerLightSpace);

        glm::mat4 SunLightCameraViewMatrix = glm::lookAt(snappedPlayerPos + sdir * 500.0f, snappedPlayerPos, up);
    
        // zNear = -1000.0f (захватывает геометрию, которая находится ВЫШЕ/БЛИЖЕ к источнику)
        // zFar = 2000.0f (позволяет длинным теням отбрасываться ДАЛЕКО за игрока)
        glm::mat4 Orto = glm::orthoRH_ZO(-shadowAreaSize, shadowAreaSize, -shadowAreaSize, shadowAreaSize, -1000.0f, 2000.0f);

        bgfx::setViewTransform(1, glm::value_ptr(SunLightCameraViewMatrix), glm::value_ptr(Orto));

        bgfx::setViewFrameBuffer(1, gBufferShadowMap);
        bgfx::setViewClear(1, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0);
        bgfx::setViewRect(1, 0, 0, uint16_t(shadowMapResolution), uint16_t(shadowMapResolution));
        bgfx::touch(1);

        if (isInstancingSupported) {
            for (auto& [mesh, instanceVector] : Instancing) {
                DrawInstancing(mesh, false, 1, &shadowMapProgram, true);
            }
        } else {
            DrawWorld(World, nullptr, 1, &shadowMapProgram, true);
        }

        glm::mat4 biasMatrix(
            0.5f,  0.0f, 0.0f, 0.0f,
            0.0f, -0.5f, 0.0f, 0.0f,
            0.0f,  0.0f, 1.0f, 0.0f,
            0.5f,  0.5f, 0.0f, 1.0f
        );

        auto shadowMatrix = biasMatrix * Orto * SunLightCameraViewMatrix;
        bgfx::setUniform(u_shadowMatrix, glm::value_ptr(shadowMatrix));
    }


    
    bgfx::setViewFrameBuffer(2, gBufferLight);
    bgfx::setViewClear(2, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0); 
    bgfx::setViewRect(2, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferNormal,   gBufferTextures[1]);
    bgfx::setTexture(1, s_gBufferDepth,    gBufferTextures[3]);

    // Свет
    
    auto& primitives = Meshes.at("Primitive");
    for (auto* light : lights) {
        Color4 color = std::get<Color4>(light->getCorrectlyProperty(PropertyID::Color));
        float radius = std::get<float>(light->getCorrectlyProperty(PropertyID::Radius));
        float Intensity = std::get<float>(light->getCorrectlyProperty(PropertyID::Intensity));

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

        float lightPos[4] = { cf.position.x, cf.position.y, cf.position.z, Intensity };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4];
        color.copy(lightColor);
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
            primitives[1].set(false); // Сфера
        }
        else if (t == 1.0) {
            // Конус не особо исправен, тут нужно нормализовать и всякое
            // Но пока что SpotLight сам по себе не доступен, поэтому пускай так и будет
            // Да, тут нужны ещё правила, но пусть так
            //primitives[4].set(); // Конус
            primitives[0].set(false); // Куб
        }

        bgfx::submit(2, lightProgram);
    }


    // Солнечный свет. Оно определяется в финальном шейдере
    {
        float lightPos[4] = { 
            SunDirection.x,
            SunDirection.y,
            SunDirection.z,
            EnableWorldLight ? 1.0f : 0.0f
        };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4];
        SunColor.copy(lightColor);
        
        bgfx::setUniform(u_lightColor, lightColor);
        //bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
        //bgfx::setVertexBuffer(0, s_quadVB);
        //bgfx::setIndexBuffer(s_quadIB);
        //bgfx::submit(1, sunLightProgram);
    }

    bgfx::setViewFrameBuffer(3, gBufferTransparency);
    bgfx::setViewRect(3, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    if (isInstancingSupported) {
        for (auto& [mesh, instanceVector] : TInstancing) {
            DrawInstancing(mesh, true, 3);
        }
    }
    else {
        for (auto* t : transparency) {
            // Старый forward
            DrawPart(t, true, 3);
        }
    }


    // Теперь, когда весь этап рендеринга в 3D окончен, можем идти к более простому этапу пост-ренлеринга
    // Это финальный этап, впринципе
    // Так что там будут все встроенные эффекты
    bgfx::setViewFrameBuffer(4, BGFX_INVALID_HANDLE);
    //bgfx::setViewClear(2, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0); 
    bgfx::setViewRect(4, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferAlbedo,    gBufferTextures[0]);
    bgfx::setTexture(1, s_gBufferNormal,    gBufferTextures[1]);
    bgfx::setTexture(2, s_gBufferMaterial,  gBufferTextures[2]);
    bgfx::setTexture(3, s_gBufferDepth,     gBufferTextures[3]);
    bgfx::setTexture(4, s_gBufferLight,     gBufferLightTextures[0]);
    bgfx::setTexture(5, s_gBufferShadowMap, gBufferShadowMapTextures[0]);

    bgfx::setState(BGFX_STATE_WRITE_RGB);
    
    bgfx::setVertexBuffer(0, s_quadVB);
    bgfx::setIndexBuffer(s_quadIB);
    bgfx::submit(4, postProgram);
}