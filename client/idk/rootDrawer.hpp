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

//extern MeshMap Meshes;
//extern ImportedModelsMap ImportedModels;


extern bgfx::ProgramHandle shaderProgram;
extern bgfx::ProgramHandle lightProgram;
extern bgfx::ProgramHandle postProgram;
extern bgfx::ProgramHandle transparencyProgram;
extern bgfx::ProgramHandle shadowMapProgram;
extern bgfx::ProgramHandle AOProgram;
extern bgfx::ProgramHandle AOBLProgram;

extern bgfx::TextureHandle NoTextureFallback;

extern bgfx::UniformHandle s_BoneInstancingMatricesMap;

extern bgfx::VertexBufferHandle s_quadVB;
extern bgfx::IndexBufferHandle s_quadIB;

extern int drawableWidth, drawableHeight;
extern int halfWidth, halfHeight;
extern bool isInstancingSupported;

extern MipuWorldAssetManager::Asset* blueNoiseAsset;

extern std::vector<Mesh> GeometricalPrimitives;

std::vector<BaseLight*> lights;
std::vector<Instance*> transparency;

static float Brightness;
static float Ambient;
static bool AOEnabled;
static Vec3 SunDirection;
static Color4 SunColor;
static bool EnableWorldLight;
static bool ShadowsEnabled;
static bool Bloom;

extern bgfx::ViewId globalViewId;

struct InstanceInfo {
    float transform[16];
    float color[4];
};


using InstancingInstanceEntity = std::pair<Mesh*, Instance*>;
std::vector<InstancingInstanceEntity> Instancing;
std::vector<InstancingInstanceEntity> TInstancing;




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
    BasePart* p = static_cast<BasePart*>(Part);

    Color4& color = p->color;
    int& primitiveType = p->shape;

    if (color.transparent() && !t) {
        if (!shdrPtr) transparency.push_back(Part);
        return;
    }
    

    float rawColor[4];
    color.copy(rawColor);
    // Функция автоматически перенесёт цвета в массив

    bgfx::setUniform(u_color, rawColor);

    float materialData[4] = {
        p->emissive, p->roughness, p->specular, p->metalness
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


    ImportedToMipuWorldModel* modelPtr = nullptr;
    if (Part->isA("MeshPart")) {
        MeshPart* mp = static_cast<MeshPart*>(p);
        MipuWorldAssetManager::Asset* ptr = mp->mdl;
        if (ptr != nullptr && ptr->confirmedType == MipuWorldAssetManager::AssetType::Model) {
            modelPtr = ptr->Imported[4].get<ClientMeshImport::Data>()->ptr;
        }
    }

    if (modelPtr) {
        auto& meshes = modelPtr->meshes;
        for(size_t i = 0; i < meshes.size(); ++i) {
            bgfx::setTransform(glm::value_ptr(p->getMatrix()));
            setPartDrawState(false, t, d);

            meshes[i].set(true, false); // Скиннинг потом
            bgfx::submit(vid, *shdr);
        }
    } else {
        bgfx::setTransform(glm::value_ptr(p->getMatrix()));
        setPartDrawState(true, t, d);

        // А вот здесь совсем примитивные (Part и BasePart)
        int i = primitiveType >= GeometricalPrimitives.size() ? 0 : primitiveType;
        GeometricalPrimitives[i].set(true, false);
        
        bgfx::submit(vid, *shdr);
    }
}

void InstancePart(Instance* Part) {
    std::vector<Mesh*> usingMeshes;
    
    BasePart* p = static_cast<BasePart*>(Part);

    Color4& color = p->color;

    bool t = color.transparent();
    
    ImportedToMipuWorldModel* modelPtr = nullptr;
    if (Part->isA("MeshPart")) {
        MeshPart* mp = static_cast<MeshPart*>(p);
        MipuWorldAssetManager::Asset* ptr = mp->mdl;
        if (ptr != nullptr && ptr->confirmedType == MipuWorldAssetManager::AssetType::Model) {
            modelPtr = ptr->Imported[4].get<ClientMeshImport::Data>()->ptr;
        }
    }

    if (modelPtr) {
        auto& meshes = modelPtr->meshes;
        for(size_t i = 0; i < meshes.size(); ++i) {
            auto* ptr = &meshes[i];
            usingMeshes.push_back(ptr);
        }
    } else {
        int& primitiveType = p->shape;
        
        int i = primitiveType >= GeometricalPrimitives.size() ? 0 : primitiveType;

        usingMeshes.push_back(&GeometricalPrimitives[i]);
    }

    // Вторая фаза
    for (auto* mesh : usingMeshes) {
        if (!t) Instancing.push_back({mesh, Part});
        else TInstancing.push_back({mesh, Part});
    }
}

void resortInstancing() {
    std::sort(Instancing.begin(), Instancing.end());
    std::sort(TInstancing.begin(), TInstancing.end());
}


/*

Карта костей
UPD: и морфов(ключей формы)

*/

constexpr size_t MAX_STACK_BONES = 256;


void generateBoneMapForInstancing(bool t) {
    // Критическая проблема:
    // Два вектора снизу - собранные линейные данные в случае:
    // TInstancing - если объект имеет прозрачность. Данные идут в forward+instancing шейдер с прозрачностью
    // Instancing - нормальные объекты, они уже просто идут в стандартный шейдер с альбедо, глубиной и другими полезными данными
    // В основном цикле функция вызывается дважды для всех случаев t(последнее значение - true)
    // В конечном счёте функция просто тупо перезапишет все значения

    // upd: проблема частично устранена
    auto& currentVector = t ? TInstancing : Instancing;
    if (currentVector.empty()) return;

    const size_t totalSize = currentVector.size();
    size_t startIdx = 0;

    // Сканируем плоский отсортированный вектор отрезками
    while (startIdx < totalSize) {
        Mesh* m = currentVector[startIdx].first;

        // Определяем границы текущего батча (все инстансы одного Mesh)
        size_t endIdx = startIdx;
        while (endIdx < totalSize && currentVector[endIdx].first == m) {
            ++endIdx;
        }

        const size_t numInstances = endIdx - startIdx;

        // Быстрые проверки метаданных меша (один раз на весь батч)
        if (!m->hasSkinning && !m->hasMorphs) {
            startIdx = endIdx;
            continue;
        }

        auto* mdl = m->importedModelParent;
        if (mdl == nullptr || m->skinIndex >= static_cast<int>(mdl->skeletons.size())) {
            startIdx = endIdx;
            continue;
        }

        size_t numBones;
        uint16_t morphCount;

        Skinning::Skeleton* skeleton = nullptr;

        if (m->hasSkinning) {
            skeleton = &mdl->skeletons.at(m->skinIndex);
            numBones = skeleton->bones.size();
        } else {
            numBones = 0;
        }

        if (m->hasMorphs) {
            morphCount = m->morphCount;
        } else {
            morphCount = 0;
        }
        
        if (numBones == 0 && morphCount == 0) {
            startIdx = endIdx;
            continue;
        }

        // Выделение памяти под текстуру bgfx для всего батча
        auto& entity = t ? m->boneMaps[0] : m->boneMaps[1];//BoneMap::getMap(m, numBones, numInstances, morphCount);
        entity.initIfNeeded(numBones, numInstances, morphCount);

        const auto& mPixRounded = entity.mPixRounded; // Количество выделенных количество пикселей по Y на RGBA ДЛЯ МОРФОВ

        const bgfx::Memory* mem = bgfx::alloc(entity.width * entity.height * 4 * sizeof(float));
        glm::mat4* boneDataMemory = reinterpret_cast<glm::mat4*>(mem->data);

        // Используем статический кэш инвертированной матрицы меша
        const glm::mat4& invMeshTransform = m->invGlobalTransform;

        // Параллельный расчет инстансов внутри сгруппированного отрезка
        // Порог поднят до 32, так как итерация стала очень легковесной

        std::vector<glm::mat4> threadDynamicBuffer;
        #pragma omp parallel for if(numInstances > 64) schedule(static) private(threadDynamicBuffer)
        for (int i = 0; i < static_cast<int>(numInstances); ++i) {
            // Достаем MeshPart напрямую из пред-отсортированного вектора
            MeshPart* mp = static_cast<MeshPart*>(currentVector[startIdx + i].second);

            
            const auto& localTransformsPool = mp->skinningLocalTransformByIndices;
            const size_t poolSize = localTransformsPool.size();

            
            // Смещение в общем буфере bgfx для текущего инстанса
            glm::mat4* instanceOut = boneDataMemory + (i * (numBones+mPixRounded));
            float* instanceMorphOut = reinterpret_cast<float*>(instanceOut + numBones);

            if (m->hasSkinning) {
                // Буфер для иерархии костей на стеке без использования VLA
                glm::mat4 instanceTransformsBuffer[MAX_STACK_BONES];
                glm::mat4* instanceTransforms = instanceTransformsBuffer;

                if (numBones > MAX_STACK_BONES) {
                    // Вроде как-то так я понял смысл этой реализации:
                    // Если костей слишком много
                    // Алгоритм перейдёт на динамическое выделение
                    // из стека в кучу

                    threadDynamicBuffer.resize(numBones); // Работу выполняет раз, в остальное время ничего не совершает
                    instanceTransforms = threadDynamicBuffer.data();
                }


                for (int boneID : skeleton->topologicalOrder) {
                    const auto& bone = skeleton->bones[boneID];

                    int targetIndx = static_cast<int>(boneID);

                    glm::mat4 localMat = bone.localTransform; // Дефолтное значение
    
                    if (targetIndx >= 0 && targetIndx < static_cast<int>(poolSize) && mp->InstancesByIndices[targetIndx] != nullptr) {
                        // Если для этого индекса кости есть живой SkinningBone, берем его матрицу
                        localMat = localTransformsPool[targetIndx];
                    }

                    // Умножение матриц
                    if (bone.parentIndex >= 0 && bone.parentIndex < (int)numBones) {
                        instanceTransforms[boneID] = instanceTransforms[bone.parentIndex] * localMat;
                    } else {
                        instanceTransforms[boneID] = bone.bindParentNodeWorld * localMat;
                    }

                    instanceOut[boneID] = invMeshTransform * instanceTransforms[boneID] * bone.invBindMatrix;
                    //std::cout << "[Client] " << glm::to_string(instanceOut[boneID]) << std::endl;
                }
            }

            for (int m = 0; m < static_cast<int>(morphCount); ++m) {
                if (m>=mp->morphByIndex.size()) {
                    instanceMorphOut[m] = 0.0f;
                } else {
                    instanceMorphOut[m] = mp->morphByIndex[m];
                }
            }

            if (numBones > MAX_STACK_BONES) {
                threadDynamicBuffer.clear(); 
            }
        }

        bgfx::updateTexture2D(entity.texture, 0, 0, 0, 0, entity.width, entity.height, mem);

        // Шагаем к следующему мешу
        startIdx = endIdx;
    }
}




void DrawInstancing(bool t, int vid = 0, bgfx::ProgramHandle* shdrPtr = nullptr, bool d = false) {
    bgfx::ProgramHandle* shdr = shdrPtr;
    if (!shdr) {
        if (!t) {
            shdr = &shaderProgram;
        } else {
            shdr = &transparencyProgram;
        }
    }

    const auto& CurrentInstancing = t ? TInstancing : Instancing;
    const uint32_t MAX_BATCH_SIZE = 16384;

    Mesh* currentMesh;

    uint32_t fromindx = 0;

    while (fromindx < CurrentInstancing.size()) {
        currentMesh = CurrentInstancing[fromindx].first;
        uint32_t size = 0;

        while ((fromindx + size) < CurrentInstancing.size() && 
               CurrentInstancing[fromindx + size].first == currentMesh && 
               size < MAX_BATCH_SIZE) 
        {
            size++;
        }

        bool isPrimitive = currentMesh->importedModelParent != nullptr;
        setPartDrawState(!isPrimitive, t, d);

        // Теперь известно fromindx - где заканчивается список
        // И size - размер, до начала
        bgfx::InstanceDataBuffer idb;
        bgfx::allocInstanceDataBuffer(&idb, size, sizeof(InstanceInfo));
        InstanceInfo* inst = (InstanceInfo*)idb.data;

        // Заполняем буффер инстансинга крч
        for (uint32_t i = 0; i < size; i++) {
            BasePart* Part = static_cast<BasePart*>(CurrentInstancing[fromindx+i].second);
            
            std::memcpy(inst[i].transform, glm::value_ptr(Part->getMatrix()), sizeof(float) * 16);

            // Цвет. Просто копирование
            Part->color.copy(inst[i].color);


            inst[i].transform[3]  = Part->emissive;  // i_data0.w
            inst[i].transform[7]  = Part->roughness; // i_data1.w
            inst[i].transform[11] = Part->specular;  // i_data2.w
            inst[i].transform[15] = Part->metalness; // i_data3.w
        }

    
        // Карта костей(если присутствует)
        // а есть ли скиннинг у модели, это будет автоматически указано в Mesh::set
        auto& boneMapEntity = t ? currentMesh->boneMaps[0] : currentMesh->boneMaps[1];
        bool isMapValid = bgfx::isValid(boneMapEntity.texture);
        if (isMapValid) bgfx::setTexture(4, s_BoneInstancingMatricesMap, boneMapEntity.texture);

    
        currentMesh->set(true, isMapValid);

        bgfx::setInstanceDataBuffer(&idb);

        bgfx::submit(vid, *shdr);

        fromindx += size;
    }
}



void DrawLighting(Instance* L) {
    Lighting* l = static_cast<Lighting*>(L);

    SunColor = l->worldlightcolor;
    EnableWorldLight = l->enableworldlight;
    ShadowsEnabled = l->shadows;
    Ambient = l->ambientoutdoor;
    AOEnabled = l->ambientocclusion;
    Brightness = l->brightness;
    SunDirection = lightDir(l->time, l->worldlightheadingdegrees);
    Bloom = l->bloom;
    
    float brightnessData[4] = { 
        l->brightness,
        l->daycycle ? 1.0f : 0.0f,
        l->sunenabled ? 1.0f : 0.0f,
        l->shadows ? 1.0f : 0.0f 
    };
    float ambientData[4]    = {
        l->ambientoutdoor, 
        l->ambientocclusion ? 1.0f : 0.0f,
        0.0f, 0.0f
    };
    float fogData[4] = {
        l->fogenabled ? 1.0f : 0.0f,
        l->fogstart, l->fogend, 0.0
    };


    
    float skyColorData[4];
    float horizonColorData[4];
    float horizon1ColorData[4];
    float fogColorData[4];

    l->skycolor.copy(skyColorData);
    l->horizoncolor.copy(horizonColorData);
    l->morningormidnighthorizoncolor.copy(horizon1ColorData);
    l->fogcolor.copy(fogColorData);
    
    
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
        

        if (child->isA("BaseLight")) {
            auto* l = static_cast<BaseLight*>(child);
            if (ch != nullptr) {
                l->absoluteTransform = 
                    (*ch->getProperty<CFrame>(PropertyID::CFrame))
                    *
                    (*child->getProperty<CFrame>(PropertyID::CFrame))
                    ;
            } else {
                l->absoluteTransform = *child->getProperty<CFrame>(PropertyID::CFrame);
            }
            lights.push_back(l);
        }
        DrawWorld(child, _ch);
    }
}

bgfx::TextureHandle* getBlueNoiseTexture() {
    // Я не уверен, вызовит ли nullptr сегфолт или что-то в таком духе
    // Я попробую заменить на заглушку. Потом посоветоюсь с кем-то
    static bgfx::TextureHandle* result = &NoTextureFallback;
    static bool once = true;
    if (once) {
        if (blueNoiseAsset->confirmedType == MipuWorldAssetManager::AssetType::Image) {
            once = false;
            result = &blueNoiseAsset->Imported[1].get<ClientImageImport::Data>()->texture;

            auto* entity = blueNoiseAsset->Imported[0].get<MipuWorldAssetManager::AssetTypes::Image::State>();

            float size[4] = {static_cast<float>(entity->width), static_cast<float>(entity->height), 0.0f, 0.0f};
            bgfx::setUniform(u_BlueNoiseSize, size);
        };
    };
    return result;
}

void drawRoot(Instance* Root, PlayerCamera* Camera) {
    //float frmidx = 0.0f;
    
    // Преобразуем в данные glm::mat4(вроде матрица4 из opengl math для bgfx)

    // Ортогоналка
    float ortho[16];
    bx::mtxOrtho(ortho,
        0.0f, (float)drawableWidth,
        (float)drawableHeight, 0.0f, 
        0.0f, 1000.0f,
        0.0f,
        bgfx::getCaps()->homogeneousDepth,
        bx::Handedness::Left);


    // Достаем свойства из камеры
    CFrame& CameraCF = Camera->cf;
    PlayerCameraMode CameraMode = (PlayerCameraMode)Camera->mode;
    float& CameraFOV = Camera->fov;

    glm::mat4 CameraMatrix = Camera->getMatrix();

    // Если тип камеры - орбитальная. Конечно лучше отказаться от этого варианта, и обновлять позиции глубоко в дереве, но прочем ладно
    if (CameraMode == PlayerCameraMode::Orbital) {
        Transformable* target = static_cast<Transformable*>(Camera->getPinnedTo());
        if (target) {
            auto a = CFrame{target->cf.position};

            CameraMatrix = a.toMat4() * CameraMatrix;
        }
    }


    glm::mat4 CameraViewMatrix = glm::inverse(CameraMatrix);

    glm::mat4 CameraProjMatrix = glm::perspective(
        glm::radians(CameraFOV),
        (float)drawableWidth / drawableHeight,
        0.1f, 350000.0f // Что они значат?
        // Окей, это нижняя и дальняя плоскость
    );


    float screenSizeData[4] = {
        float(drawableWidth),
        float(drawableHeight),
        isInstancingSupported ? 1.0f : 0.0f,
        Bloom ? 1.0f : 0.0f
    };

    bgfx::setUniform(u_ScreenSize, screenSizeData);

    lights.clear();
    transparency.clear();
    Instancing.clear();
    TInstancing.clear();

    //globalViewId++;
    bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
    bgfx::setViewFrameBuffer(globalViewId, gBuffer);
    bgfx::setViewClear(globalViewId, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0);
    bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    // Всё, что нужно достать из Root
    Instance* Lighting = nullptr;
    Instance* World = nullptr;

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
    if (Lighting != nullptr) DrawLighting(Lighting);
    if (World != nullptr) { 
        DrawWorld(World, nullptr, globalViewId);
    } else {
        return;
    }
    
    if (isInstancingSupported) {
        resortInstancing();     
        
        generateBoneMapForInstancing(false);
        generateBoneMapForInstancing(true);

        DrawInstancing(false, globalViewId);
    }


    // Теневая карта
    if (ShadowsEnabled) {
        // Увеличьте радиус охвата, если вам нужны более длинные тени от далеких объектов (например, 50-80)
        globalViewId++;
        float shadowAreaSize = 250.0f;       
        float shadowMapResolution = 2048.0f;

        glm::vec3 sdir = glm::vec3(SunDirection.x, SunDirection.y, SunDirection.z); 
        glm::vec3 playerPos = glm::vec3(CameraMatrix[3]);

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

        bgfx::setViewTransform(globalViewId, glm::value_ptr(SunLightCameraViewMatrix), glm::value_ptr(Orto));

        bgfx::setViewFrameBuffer(globalViewId, gBufferShadowMap);
        bgfx::setViewClear(globalViewId, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(shadowMapResolution), uint16_t(shadowMapResolution));
        //bgfx::touch(1);

        if (isInstancingSupported) {
            DrawInstancing(false, globalViewId, &shadowMapProgram, true);
        } else {
            DrawWorld(World, nullptr, globalViewId, &shadowMapProgram, true);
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


    globalViewId++;
    bgfx::setViewFrameBuffer(globalViewId, gBufferLight);
    bgfx::setViewClear(globalViewId, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0); 
    bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
    bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));

    bgfx::setTexture(0, s_gBufferNormal,   gBufferTextures[1]);
    bgfx::setTexture(1, s_gBufferDepth,    gBufferTextures[3]);

    // Свет
    
    const auto& primitives = GeometricalPrimitives;
    for (auto* light : lights) {
        
        // Преобразую в матрицу
        // Тут зависит от радиуса
        // В моем рендере весь размер делился на двое
        CFrame& cf = light->absoluteTransform;
        glm::mat4 m = cf.toMat4();
        m = glm::scale(m, glm::vec3(light->radius, light->radius, light->radius));

        // Передаем внутренний и внешний углы для прожектора (если это Spot)
        float innerCutoff = 0.0f;
        float outerCutoff = 0.0f;

        float t = 0.0f;
        glm::vec3 r(0.0f, -1.0f, 0.0f); // Направление
        if (light->isA("SpotLight")) {
            t = 1.0f;

            SpotLight* sp = static_cast<SpotLight*>(light);

            innerCutoff = sp->innercutoff;
            outerCutoff = sp->outercutoff;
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

        float lightPos[4] = { cf.position.x, cf.position.y, cf.position.z, light->intensity };
        bgfx::setUniform(u_lightPos, lightPos);
    
        float lightColor[4];
        light->color.copy(lightColor);
        bgfx::setUniform(u_lightColor, lightColor);
    

        float lightRadius[4] = { light->radius, innerCutoff, outerCutoff, 0.0f };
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

        bgfx::submit(globalViewId, lightProgram);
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
    }

    globalViewId++;
    bgfx::setViewFrameBuffer(globalViewId, gBufferTransparency);
    bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
    bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));

    if (isInstancingSupported) {
        DrawInstancing(true, globalViewId);
    }
    else {
        for (auto* t : transparency) {
            // Старый forward
            DrawPart(t, true, globalViewId);
        }
    }

    if (AOEnabled) {
        //bgfx::touch(4);
        //bgfx::touch(5);
        //bgfx::touch(6);

        globalViewId++;
        bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));

        bgfx::setViewFrameBuffer(globalViewId, gBufferAO);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(halfWidth), uint16_t(halfHeight));
        bgfx::setViewClear(globalViewId, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0);

        bgfx::setTexture(0, s_gBufferNormal,    gBufferTextures[1]);
        bgfx::setTexture(1, s_gBufferDepth,     gBufferTextures[3]);
        bgfx::setTexture(2, s_BlueNoise,        *getBlueNoiseTexture());

        bgfx::setState(BGFX_STATE_WRITE_R);

        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, AOProgram);
        bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));


        globalViewId++;

        float d[4] = {1.0f, 0.0f, 0.0f, 0.0f};
        bgfx::setUniform(u_AOBLDir, d);


        bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
        bgfx::setViewFrameBuffer(globalViewId, gBufferAOBL);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(halfWidth), uint16_t(halfHeight));
        bgfx::setViewClear(globalViewId, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0);

        bgfx::setTexture(0, s_gBufferAO,        gBufferAOTextures[0]);
        bgfx::setTexture(1, s_gBufferDepth,     gBufferTextures[3]);

        bgfx::setState(BGFX_STATE_WRITE_R);

        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, AOBLProgram);


        globalViewId++;
        
        d[0] = 0.0f;
        d[1] = 1.0f;
        bgfx::setUniform(u_AOBLDir, d);

        bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
        bgfx::setViewFrameBuffer(globalViewId, gBufferAOBL1);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(halfWidth), uint16_t(halfHeight));
        bgfx::setViewClear(globalViewId, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0);

        bgfx::setTexture(0, s_gBufferAO,        gBufferAOBLTextures[0]);
        bgfx::setTexture(1, s_gBufferDepth,     gBufferTextures[3]);

        bgfx::setState(BGFX_STATE_WRITE_R);

        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, AOBLProgram);
    }
    globalViewId++;


    // Теперь, когда весь этап рендеринга в 3D окончен, можем идти к более простому этапу пост-ренлеринга
    // Это финальный этап, впринципе
    // Так что там будут все встроенные эффекты
    bgfx::setViewFrameBuffer(globalViewId, gBufferPost);
    //bgfx::setViewClear(2, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0); 
    bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));

    bgfx::setTexture(0, s_gBufferAlbedo,    gBufferTextures[0]);
    bgfx::setTexture(1, s_gBufferNormal,    gBufferTextures[1]);
    bgfx::setTexture(2, s_gBufferMaterial,  gBufferTextures[2]);
    bgfx::setTexture(3, s_gBufferDepth,     gBufferTextures[3]);
    bgfx::setTexture(4, s_gBufferLight,     gBufferLightTextures[0]);
    bgfx::setTexture(5, s_gBufferShadowMap, gBufferShadowMapTextures[0]);
    bgfx::setTexture(6, s_gBufferAO,        gBufferAOBL1Textures[0]);

    bgfx::setState(BGFX_STATE_WRITE_RGB);
    
    bgfx::setViewTransform(globalViewId, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
    bgfx::setVertexBuffer(0, s_quadVB);
    bgfx::setIndexBuffer(s_quadIB);
    bgfx::submit(globalViewId, postProgram);


    if (Bloom) {
        globalViewId++;

        bgfx::setViewFrameBuffer(globalViewId, gBufferBrightPass);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
        bgfx::setTexture(0, s_gBufferAlbedo, gBufferPostTextures[0]);

        bgfx::setState(BGFX_STATE_WRITE_RGB);

        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, brightPassProgram);

        
        globalViewId++;
        bgfx::setViewFrameBuffer(globalViewId, gBufferDownSamplePass);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(halfWidth), uint16_t(halfHeight));
        bgfx::setTexture(0, s_gBufferAlbedo, gBufferBrightPassTextures[0]);

        bgfx::setState(BGFX_STATE_WRITE_RGB);

        float pixSizeData[4] = {
            1.0f/static_cast<float>(drawableWidth), 1.0f/static_cast<float>(drawableHeight),
            static_cast<float>(drawableWidth), static_cast<float>(drawableHeight)
        };
        bgfx::setUniform(u_pixelSize, pixSizeData);

        
        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, downSampleProgram);
        
        
        globalViewId++;
        float dirData[4] = {1.0f, 0.0f, 0.0f, 0.0f};
        bgfx::setViewFrameBuffer(globalViewId, gBufferBlurBlumPass);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(halfWidth), uint16_t(halfHeight));
        bgfx::setTexture(0, s_gBufferAlbedo, gBufferDownSamplePassTextures[0]);

        bgfx::setState(BGFX_STATE_WRITE_RGB);
        
        bgfx::setUniform(u_AOBLDir, dirData);

        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, blurProgram);

        globalViewId++;
        bgfx::setViewFrameBuffer(globalViewId, gBufferBlurBlumPass1);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(halfWidth), uint16_t(halfHeight));
        bgfx::setTexture(0, s_gBufferAlbedo, gBufferBlurBlumPassTextures[0]);

        dirData[0] = 0.0f;
        dirData[1] = 1.0f;
        bgfx::setUniform(u_AOBLDir, dirData);

        bgfx::setState(BGFX_STATE_WRITE_RGB);
        
        bgfx::setUniform(u_AOBLDir, dirData);

        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, blurProgram);

        
        globalViewId++;
        bgfx::setViewFrameBuffer(globalViewId, gBufferUpSamplePass);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
        bgfx::setTexture(0, s_gBufferAlbedo, gBufferBlurBlumPass1Textures[0]);

        float pixSizeData1[4] = {
            1.0f/static_cast<float>(halfWidth), 1.0f/static_cast<float>(halfHeight),
            static_cast<float>(halfWidth), static_cast<float>(halfHeight)
        };
        bgfx::setUniform(u_pixelSize, pixSizeData1);

        bgfx::setState(BGFX_STATE_WRITE_RGB);

        bgfx::setVertexBuffer(0, s_quadVB);
        bgfx::setIndexBuffer(s_quadIB);
        bgfx::submit(globalViewId, upSampleProgram);
    }
    globalViewId++;



    bgfx::setViewTransform(globalViewId, nullptr, ortho);

    // Финал
    bgfx::setViewFrameBuffer(globalViewId, BGFX_INVALID_HANDLE);
    bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
    bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_MSAA);

    bgfx::setTexture(0, s_gBufferAlbedo, gBufferPostTextures[0]);
    bgfx::setTexture(1, s_gBufferAO,     gBufferUpSamplePassTextures[0]); // Переиспользован

    bgfx::setVertexBuffer(0, s_quadVB);
    bgfx::setIndexBuffer(s_quadIB);
    bgfx::submit(globalViewId, finalProgram);

    //frmidx += 1.0f;
}