#pragma once


#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/euler_angles.hpp>

#include "../Instance.hpp"
#include "../Transformable/Transformable.hpp"
#include "../InstancePointer.hpp"
#include "../../structures/coords.hpp"

#include "UserInputService.hpp"
#include "../model/Model.hpp"
#include "../part/BasePart.hpp"

#include "../../utils/rotateVector.hpp"

#include <string>

enum class PlayerCameraMode : uint8_t {
    None,
    Freecam,
    Orbital
};

class PlayerCamera : public Transformable {
    // Вообще, этот класс будет у каждого клиента свой
    // Но пока что идеи, как это сделать, нету
    // Сервер может буквально взять и создать его, и это реплицируется всем
    // Не отрицается, что клиент просто будет наглупо иметь доступ к своему через переменную
    public:
        Instance* pinnedToCached = nullptr;
        PlayerCamera() : Transformable() {
            divideByHalf = false;
            //className = "Camera";
		    classNames.push_back("PlayerCamera");
            setProperty(PropertyID::Name, "PlayerCamera");

            destroyable = false;
            saveable = false;

            // Интерполяция практически не поддерживается
            PropertiesData[PropertyID::Camera].canLerp = false;

            //registerProperty(PropertyID::CFrame, CFrame::zero());
            registerProperty(PropertyID::FOV, 90.0f, {true});
            registerProperty(PropertyID::Sensitivity, 0.5f);
            registerProperty(PropertyID::Mode, (int)PlayerCameraMode::Freecam);
            registerProperty(PropertyID::FreecamSpeed, 35.0f);
            registerProperty(PropertyID::Distance, 25.0f, {true});

            registerProperty(PropertyID::PinnedTo, InstancePointer::zero());

            /*this->onPropertyChanged.connect([this](const std::string& key, const std::string& whoami) {
                if (key == "PinnedTo") {
                    pinnedToCached = nullptr;
                }
                if (key == "Mode") {
                    std::string mode = std::get<std::string>(this->getCorrectlyProperty("Mode"));
                    float distance = std::get<float>(this->getCorrectlyProperty("Distance"));

                    if (mode == "Orbital") {
                        this->setProperty("CFrame",
                            CFrame{
                                distance, 0, 0,
                                0, 90, 0
                            },
                        false, "event");
                    } else {
                        if (pinnedToCached) {
                            CFrame c = std::get<CFrame>(pinnedToCached->getCorrectlyProperty("CFrame"));
                            CFrame camCf = std::get<CFrame>(pinnedToCached->getCorrectlyProperty("CFrame"));
                            camCf.position = camCf.position + c.position;
                            this->setProperty("CFrame", camCf, false, "event");
                            pinnedToCached = nullptr;
                        }
                    }
                }
            });*/
        }
        void update(float dt) override {
            PlayerCameraMode Mode = (PlayerCameraMode)std::get<int>(this->getCorrectlyProperty(PropertyID::Mode));
            if (Mode == PlayerCameraMode::None) return;

            Instance::update(dt); // У сырого Instance есть своя логика

            Instance* Root = this->getRoot(); // Если объект не привязан, он просто укажет на самого себя
            Instance* RawUserInputService = Root->findFirstChildWhichIsA("UserInputService");

            if (!RawUserInputService) return;
            UserInputService* uis = static_cast<UserInputService*>(RawUserInputService);
            const InstancePointer& uisUsingCamera = std::get<InstancePointer>((*uis)[PropertyID::Camera]);

            if (uisUsingCamera.InstanceID != this->InstanceID) return;

            if (Mode == PlayerCameraMode::Freecam) {
                float freecamSpeed = std::get<float>(this->getCorrectlyProperty(PropertyID::FreecamSpeed));
                Vec3 m = Vec3::zero();

                if (uis->isKeyPressed("Left Shift")) freecamSpeed *= 50.0f;

                if (uis->isKeyPressed("W")) m.z -= freecamSpeed * dt; 
                if (uis->isKeyPressed("S")) m.z += freecamSpeed * dt; 
                if (uis->isKeyPressed("A")) m.x -= freecamSpeed * dt;
                if (uis->isKeyPressed("D")) m.x += freecamSpeed * dt;

                if (uis->isKeyPressed("E")) m.y += freecamSpeed * dt; 
                if (uis->isKeyPressed("Q")) m.y -= freecamSpeed * dt;

                if (m.x != 0 || m.y != 0 || m.z != 0) {
                    CFrame camCF = std::get<CFrame>(this->getCorrectlyProperty(PropertyID::CFrame));
                    this->setProperty(PropertyID::CFrame, camCF * m, false, true, "event");
                }
            }
        }
        
        void handleInput(float dx, float dy) {
            float sensitivity = std::get<float>((*this)[PropertyID::Sensitivity]);
    
            static float currentYaw = 0.0f;
            static float currentPitch = 0.0f;

            currentYaw   += dx * sensitivity;
            currentPitch += dy * sensitivity;

            if (currentPitch > 89.0f)  currentPitch = 89.0f;
            if (currentPitch < -89.0f) currentPitch = -89.0f;

            Rotation newRot = Rotation::fromEulerXYZ(
                currentPitch * deg2rad, 
                currentYaw   * deg2rad, 
                0.0f
            );

            PlayerCameraMode mode = (PlayerCameraMode)std::get<int>(this->getCorrectlyProperty(PropertyID::Mode));
            float distance = std::get<float>((*this)[PropertyID::Distance]);

            if (mode == PlayerCameraMode::Orbital) {
                Instance* target = getPinnedTo();
                CFrame targetCf = std::get<CFrame>(target->getCorrectlyProperty(PropertyID::CFrame));

                Vec3 backDir = rotateVector(newRot, {0.0f, 0.0f, 1.0f});

                Vec3 newPos{
                    backDir.x * distance,
                    backDir.y * distance,
                    backDir.z * distance
                };

                setProperty(PropertyID::CFrame, CFrame{ newPos, newRot }, "event");
            } else {
                CFrame camCf = std::get<CFrame>(getCorrectlyProperty(PropertyID::CFrame));
                setProperty(PropertyID::CFrame, CFrame{ camCf.position, newRot }, "event");
            }
        }

        Instance* getPinnedTo() {
            PlayerCameraMode Mode = (PlayerCameraMode)std::get<int>(this->getCorrectlyProperty(PropertyID::Mode));
            if (Mode == PlayerCameraMode::Freecam) return nullptr;

            if (pinnedToCached) return pinnedToCached;

            InstancePointer pinnedTo = std::get<InstancePointer>(this->getCorrectlyProperty(PropertyID::PinnedTo));
            Instance* target = pinnedTo.resolve();
            if (target == nullptr) return nullptr;
            

            if (target->isA("Model")) {
                Model* a = dynamic_cast<Model*>(target);
                BasePart* b = a->getPrimaryPart();
                if (b) {
                    target = dynamic_cast<Instance*>(b);
                } else {
                    bool found = false;
                    for(auto* child : target->children) {
                        if(child->isA("BasePart")) {
                            target = child;
                            found = true;
                            break;
                        }
                    }
                }
            } else if (!target->isA("BasePart")) { 
                return nullptr;
            }
            pinnedToCached = target;
            return target;
        }
};