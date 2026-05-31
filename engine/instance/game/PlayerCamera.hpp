#pragma once


#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/euler_angles.hpp>

#include "../Instance.hpp"

#include "../../structures/coords.hpp"
#include "UserInputService.hpp"
#include "../model/Model.hpp"
#include "../part/BasePart.hpp"

#include <string>

class PlayerCamera : public Instance {
    // Вообще, этот класс будет у каждого клиента свой
    // Но пока что идеи, как это сделать, нету
    // Сервер может буквально взять и создать его, и это реплицируется всем
    // Не отрицается, что клиент просто будет наглупо иметь доступ к своему через переменную
    public:
        Instance* pinnedToCached = nullptr;
        PlayerCamera() : Instance() {
            //className = "Camera";
		    classNames.push_back("PlayerCamera");
            setProperty("Name", "PlayerCamera");

            destroyable = false;
            saveable = false;

            registerProperty("CFrame", CFrame::zero());
            registerProperty("FOV", 90.0f, {true});
            registerProperty("Sensitivity", 0.5f);
            registerProperty("Mode", "freecam");
            registerProperty("FreecamSpeed", 10.0f);
            registerProperty("Distance", 25.0f, {true});
            /*
            registerProperty("PinnedTo", nullptr); 

            Instance в качестве свойства нельзя указать 
            т.к. PropertyValue появляется значительно раньше, чем сам Instance

            */
            registerProperty("PinnedTo", "");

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
            std::string Mode = std::get<std::string>(this->getCorrectlyProperty("Mode"));
            if (Mode == "none") return;

            Instance::update(dt); // У сырого Instance есть своя логика

            Instance* Root = this->getRoot(); // Если объект не привязан, он просто укажет на самого себя
            Instance* RawUserInputService = Root->findFirstChildWhichIsA("UserInputService");

            if (!RawUserInputService) return;
            UserInputService* uis = static_cast<UserInputService*>(RawUserInputService);
            if (std::get<std::string>((*uis)["Camera"]) != this->InstanceID) return;

            if (Mode == "freecam") {
                float freecamSpeed = std::get<float>(this->getCorrectlyProperty("FreecamSpeed"));
                Vec3 m = Vec3::zero();

                if (uis->isKeyPressed("Left Shift")) freecamSpeed *= 15.0f;

                if (uis->isKeyPressed("W")) m.z -= freecamSpeed * dt; 
                if (uis->isKeyPressed("S")) m.z += freecamSpeed * dt; 
                if (uis->isKeyPressed("A")) m.x -= freecamSpeed * dt;
                if (uis->isKeyPressed("D")) m.x += freecamSpeed * dt;

                if (uis->isKeyPressed("E")) m.y += freecamSpeed * dt; 
                if (uis->isKeyPressed("Q")) m.y -= freecamSpeed * dt;

                if (m.x != 0 || m.y != 0 || m.z != 0) {
                    CFrame camCF = std::get<CFrame>(this->getCorrectlyProperty("CFrame"));
                    this->setProperty("CFrame", camCF * m, false, true, "event");
                }
            }
        }
        void handleInput(float dx, float dy) {
            float sensitivity = std::get<float>((*this)["Sensitivity"]);
            float dyaw = -dx * sensitivity;
            float dpitch = -dy * sensitivity;
    
            std::string mode = std::get<std::string>(getCorrectlyProperty("Mode"));
            std::string pinnedToID = std::get<std::string>(getCorrectlyProperty("PinnedTo"));
            float distance = std::get<float>((*this)["Distance"]);
            CFrame camCf = std::get<CFrame>(getCorrectlyProperty("CFrame"));

            if (mode == "orbital") {
                Instance* target = getPinnedTo();

                CFrame targetCf = std::get<CFrame>(target->getCorrectlyProperty("CFrame"));
        
                float newYaw = camCf.rotation.yaw - dyaw;
                float newPitch = camCf.rotation.pitch - dpitch;

                // Ограничиваем наклон, чтобы не перевернуться (Clamping)
                if(newPitch > 89.0f) newPitch = 89.0f;
                if(newPitch < -89.0f) newPitch = -89.0f;

                /*auto mat = Magnum::Matrix4::translation({targetCf.position.x, targetCf.position.y, targetCf.position.z})
                        * Magnum::Matrix4::rotationY(Magnum::Deg(newYaw))
                        * Magnum::Matrix4::rotationX(Magnum::Deg(newPitch))
                        * Magnum::Matrix4::translation({0.0f, 0.0f, distance});*/
                
                auto m = glm::mat4(1.0f);
                
    	        //m = glm::translate(m, glm::vec3(targetCf.position.x, targetCf.position.y, targetCf.position.z));
    
                m = glm::rotate(m, glm::radians(newYaw),   glm::vec3(0, 1, 0));
                m = glm::rotate(m, glm::radians(newPitch), glm::vec3(1, 0, 0));
    
                m = glm::translate(m, glm::vec3(0.0f, 0.0f, distance));

                auto newPos = glm::vec3(m[3]);

                //auto newPos = mat.translation();

                setProperty("CFrame",
                    CFrame{
                        newPos.x,
                        newPos.y,
                        newPos.z,
                        newPitch, newYaw, 0.0f
                    },
                    "event"
                );

            } else {
                setProperty("CFrame",
                    CFrame{
                        camCf.position.x, camCf.position.y, camCf.position.z,
                        camCf.rotation.pitch - dpitch,
                        camCf.rotation.yaw - dyaw,
                        camCf.rotation.roll,
                    },
                    "event"
                );
            }
        }

        Instance* getPinnedTo() {
            std::string Mode = std::get<std::string>(this->getCorrectlyProperty("Mode"));
            if (Mode == "freecam") return nullptr;

            if (pinnedToCached) return pinnedToCached;

            std::string pinnedTo = std::get<std::string>(this->getCorrectlyProperty("PinnedTo"));
            Instance* target = nullptr;
            try {
                target = &this->getRoot()->getInstanceByID(pinnedTo);
            } catch(...) {return nullptr;}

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