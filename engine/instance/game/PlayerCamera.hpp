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

#include "../../structures/keycode.hpp"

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
        float fov = 90.f;
        float lfov = 90.f;

        float sensitivity = 0.5f;
        int mode = (int)PlayerCameraMode::Freecam;
        float freecamspeed = 35.f;
        
        float distance = 25.f;
        float ldistance = 25.f;

        InstancePointer pinnedto{0};


        Instance* pinnedToCached = nullptr;
        PlayerCamera() : Transformable() {
            divideByHalf = false;

		    classNames.push_back("PlayerCamera");
            setProperty<std::string>(PropertyID::Name, "PlayerCamera");

            destroyable = false;
            saveable = false;


            //registerProperty(PropertyID::CFrame, CFrame::zero());
            registerProperty(PropertyID::FOV, &PlayerCamera::fov, {}, &PlayerCamera::lfov);
            registerProperty(PropertyID::Sensitivity, &PlayerCamera::sensitivity);
            registerProperty(PropertyID::Mode, &PlayerCamera::mode);
            registerProperty(PropertyID::FreecamSpeed, &PlayerCamera::freecamspeed);
            registerProperty(PropertyID::Distance, &PlayerCamera::distance, {}, &PlayerCamera::ldistance);

            registerProperty(PropertyID::PinnedTo, &PlayerCamera::pinnedto);

            
            //auto& d = getPropertyData(PropertyID::CFrame);
            //d.canLerp = false;
            onPropertyChanged.connect([this](PropertyID key, const std::string& whoami) {
                if (key == PropertyID::PinnedTo) {
                    pinnedToCached = nullptr;
                }
            });
            onPropertyLerping.connect([this](PropertyID key) {
                if (key == PropertyID::Distance) {
                    handleInput(0.f, 0.f);
                }
            });
        }

        void update(float dt) override {
            PlayerCameraMode Mode = (PlayerCameraMode)mode;
            if (Mode == PlayerCameraMode::None) return;

            Instance::update(dt); // У сырого Instance есть своя логика

            Instance* Root = this->getRoot(); // Если объект не привязан, он просто укажет на самого себя
            Instance* RawUserInputService = Root->findFirstChildWhichIsA("UserInputService");

            if (!RawUserInputService) return;
            UserInputService* uis = static_cast<UserInputService*>(RawUserInputService);
            const InstancePointer& uisUsingCamera = uis->camera;

            if (uisUsingCamera.InstanceID != this->InstanceID) return;

            if (Mode == PlayerCameraMode::Freecam) {
                float freecamSpeed = freecamspeed;
                Vec3 m = Vec3::zero();

                if (uis->isKeyPressed(KeyCode::Key_LShift)) freecamSpeed *= 50.0f;

                if (uis->isKeyPressed(KeyCode::Key_W)) m.z -= freecamSpeed * dt; 
                if (uis->isKeyPressed(KeyCode::Key_S)) m.z += freecamSpeed * dt; 
                if (uis->isKeyPressed(KeyCode::Key_A)) m.x -= freecamSpeed * dt;
                if (uis->isKeyPressed(KeyCode::Key_D)) m.x += freecamSpeed * dt;

                if (uis->isKeyPressed(KeyCode::Key_E)) m.y += freecamSpeed * dt; 
                if (uis->isKeyPressed(KeyCode::Key_Q)) m.y -= freecamSpeed * dt;

                if (m.x != 0 || m.y != 0 || m.z != 0) {
                    CFrame camCF = cf; // Унаследован от Transofmable
                    this->setProperty(PropertyID::CFrame, camCF * m, true, false, "event");
                }
            }
        }
        
        
        float currentYaw = 0.0f;
        float currentPitch = 0.0f;
        void handleInput(float dx, float dy) {
            currentYaw   += dx * sensitivity;
            currentPitch += dy * sensitivity;

            if (currentPitch > 89.0f)  currentPitch = 89.0f;
            if (currentPitch < -89.0f) currentPitch = -89.0f;

            Rotation newRot = Rotation::fromEulerXYZ(
                currentPitch * deg2rad, 
                currentYaw   * deg2rad, 
                0.0f
            );

            PlayerCameraMode cammode = (PlayerCameraMode)mode;

            if (cammode == PlayerCameraMode::Orbital) {
                Vec3 backDir = rotateVector(newRot, {0.0f, 0.0f, 1.0f});

                Vec3 newPos{
                    backDir.x * distance,
                    backDir.y * distance,
                    backDir.z * distance
                };

                setProperty(PropertyID::CFrame, CFrame{ newPos, newRot }, true, false, "event");
            } else {
                setProperty(PropertyID::CFrame, CFrame{ cf.position, newRot }, true, false, "event");
            }
        }

        Instance* getPinnedTo() {
            PlayerCameraMode Mode = (PlayerCameraMode)mode;
            if (Mode == PlayerCameraMode::Freecam) return nullptr;

            if (pinnedToCached) return pinnedToCached;

            Instance* target = pinnedto.resolve();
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