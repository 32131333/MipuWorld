#pragma once

#include "../Instance.hpp"
#include "../model/Model.hpp"
#include "../part/BasePart.hpp"
#include "../game/UserInputService.hpp"
#include "../../structures/coords.hpp"

#include "../../utils/rotateVector.hpp"

#include <string>

class Character : public Instance {
    public:
        bool dead = false;
        Character() : Instance() {
            classNames.push_back("Character");
            setProperty(PropertyID::Name, "Character");

            registerProperty(PropertyID::Health, 100.0f);
            registerProperty(PropertyID::MaxHealth, 100.0f);

            registerProperty(PropertyID::RegenerationSpeed, 0.1f);
            
            registerProperty(PropertyID::WalkSpeed, 16.0f);
            registerProperty(PropertyID::RunSpeedMultipler, 10.0f);

            registerProperty(PropertyID::JumpPower, 16.0f);
        }
        void walk(Vec3 dir, bool jumping = false) {
            Instance* RawModel = this->getParentUntilIsA("Model");
            if (!RawModel) return;

            Model* mdl = dynamic_cast<Model*>(RawModel);
            BasePart* part = mdl->getPrimaryPart();

            

            if (!part) return;


            if (jumping) {
                Vec3 vel = std::get<Vec3>(part->getCorrectlyProperty("Velocity"));
                if (std::abs(vel.y) < 0.01f) {
                    dir.y += std::get<float>(this->getCorrectlyProperty("JumpPower"));
                };
            }
            part->fireOnAny(std::string("imp;")+dir.toString());
        }
        void update(float dt) override {
            Instance::update(dt);
            //return;
            if (this->dead) return;

            SideInfo* inf = this->whoami();
            Instance* owner = this->getOwner();
            Instance* RawModel = this->getParentUntilIsA("Model");


            if (this->OwnerID != inf->PlayerID) {
                //std::cout << "[System] " << OwnerID << " is not " << inf->PlayerID << " :<" << std::endl;
                return;
            }; // Если мы не управляем им, игнорим
            if (inf->Side != 0 || !RawModel) return; // Side = 0 -> клиент

            
            if (owner) {
                InstancePointer& PlayerControlling = std::get<InstancePointer>(owner->getCorrectlyProperty(PropertyID::Character));
                if (RawModel->InstanceID != PlayerControlling.InstanceID) {
                    return;
                }
            }

            // Передвижение

            float WalkSpeed = std::get<float>(this->getCorrectlyProperty("WalkSpeed"));
            float RunSpeedMultipler = std::get<float>(this->getCorrectlyProperty("RunSpeedMultipler"));

            float JumpPower = std::get<float>(this->getCorrectlyProperty("JumpPower"));

            if (WalkSpeed == 0 && JumpPower == 0) return;

            Instance* Root = this->getRoot();
            if (!Root) return;

            Instance* Camera = Root->findFirstChildWhichIsA("PlayerCamera");
            Instance* RawUserInputService = Root->findFirstChildWhichIsA("UserInputService");
            if (!Camera || !RawUserInputService) return;

            CFrame cf = std::get<CFrame>(Camera->getCorrectlyProperty("CFrame"));
            UserInputService* uis = dynamic_cast<UserInputService*>(RawUserInputService);

            /*Vec3 dirF = Vec3::fromRotation({0, cf.rotation.yaw, 0});
            Vec3 dirR{-dirF.z, 0, dirF.x};
            dirF.y = 0.0f;*/
            
            // Направление взгляда без учета наклона по вертикали (проекция на плоскость XZ)
            Vec3 forward = rotateVector(cf.rotation, {0.0f, 0.0f, -1.0f}); // или {0, 0, 1} в зависимости от вашей оси Z
            Vec3 dirF{ forward.x, 0.0f, forward.z };

            // Нормализуем, если камера смотрела строго вверх/вниз
            /*float len = std::sqrt(dirF.x * dirF.x + dirF.z * dirF.z);
            if (len > 1e-5f) {
                dirF.x /= len;
                dirF.z /= len;
            } else {
                dirF = {0.0f, 0.0f, -1.0f};
            }*/

            // Правый вектор (перпендикуляр)
            Vec3 dirR{ -dirF.z, 0.0f, dirF.x };

            Vec3 moveDir{0.0f, 0.0f, 0.0f};

            if (uis->isKeyPressed("W")) moveDir += dirF; 
            if (uis->isKeyPressed("S")) moveDir -= dirF; 
            if (uis->isKeyPressed("D")) moveDir += dirR; 
            if (uis->isKeyPressed("A")) moveDir -= dirR; 
            moveDir = moveDir.normalized();

            if (uis->isKeyPressed("Left Shift")) WalkSpeed *= RunSpeedMultipler;

            moveDir = moveDir * WalkSpeed;


            bool jumping = uis->isKeyPressed("Space");
            /*if (moveDir.x != 0 || moveDir.y != 0 || moveDir.z != 0 || jumping) {
                walk(moveDir, jumping);
            }*/
            walk(moveDir, jumping);

            
            // Здоровье
            /*float rg = std::get<float>(getCorrectlyProperty("RegenerationSpeed"));
            float h = std::get<float>(getCorrectlyProperty("Health"));
            float hm = std::get<float>(getCorrectlyProperty("MaxHealth"));

            if (h <= 0) {
                this->dead = true;
                return;
            }

            if (rg > 0 && hm>h) {
                setProperty("Health", std::max(h+rg*dt, hm), "update");
            }*/
        }
};