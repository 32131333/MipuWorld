#pragma once

#include "../Instance.hpp"
#include "../model/Model.hpp"
#include "../part/BasePart.hpp"
#include "../game/UserInputService.hpp"
#include "../../structures/coords.hpp"

#include "../../utils/rotateVector.hpp"

#include "../../structures/keycode.hpp"

#include <string>

class Character : public Instance {
    public:
        float walkspeed = 16.f;
        float runmultipler = 10.f;
        float jumppower = 16.f;    

        Character() : Instance() {
            classNames.push_back("Character");
            setProperty(PropertyID::Name, "Character");
            
            registerProperty(PropertyID::WalkSpeed, &Character::walkspeed);
            registerProperty(PropertyID::RunSpeedMultipler, &Character::runmultipler);

            registerProperty(PropertyID::JumpPower, &Character::jumppower);
        }
        void walk(Vec3 dir, bool jumping = false) {
            Instance* RawModel = this->getParentUntilIsA("Model");
            if (!RawModel) return;

            Model* mdl = dynamic_cast<Model*>(RawModel);
            BasePart* part = mdl->getPrimaryPart();

            

            if (!part) return;


            if (jumping) {
                const Vec3& vel = part->velocity;
                if (std::abs(vel.y) < 0.01f) {
                    dir.y += jumppower;
                };
            }
            part->fireOnAny(std::string("imp;")+dir.toString());
        }
        void update(float dt) override {
            Instance::update(dt);

            SideInfo* inf = this->whoami();
            Instance* owner = this->getOwner();
            Instance* RawModel = this->getParentUntilIsA("Model");


            if (this->OwnerID != inf->PlayerID) {
                //std::cout << "[System] " << OwnerID << " is not " << inf->PlayerID << " :<" << std::endl;
                return;
            }; // Если мы не управляем им, игнорим
            if (inf->Side != 0 || !RawModel) return; // Side = 0 -> клиент

            
            if (owner) {
                InstancePointer* PlayerControlling = owner->getProperty<InstancePointer>(PropertyID::Character);
                if (RawModel->InstanceID != PlayerControlling->InstanceID) {
                    return;
                }
            }

            // Передвижение
            float WalkSpeed=walkspeed;
            float JumpPower=jumppower;

            if (walkspeed == 0 && jumppower == 0) return;

            Instance* Root = this->getRoot();
            if (!Root) return;

            Instance* Camera = Root->findFirstChildWhichIsA("PlayerCamera");
            Instance* RawUserInputService = Root->findFirstChildWhichIsA("UserInputService");
            if (!Camera || !RawUserInputService) return;

            Transformable* tfcam = static_cast<Transformable*>(Camera);

            UserInputService* uis = dynamic_cast<UserInputService*>(RawUserInputService);

            /*Vec3 dirF = Vec3::fromRotation({0, cf.rotation.yaw, 0});
            Vec3 dirR{-dirF.z, 0, dirF.x};
            dirF.y = 0.0f;*/
            
            // Направление взгляда без учета наклона по вертикали (проекция на плоскость XZ)
            Vec3 forward = rotateVector(tfcam->cf.rotation, {0.0f, 0.0f, -1.0f}); // или {0, 0, 1} в зависимости от вашей оси Z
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

            if (uis->isKeyPressed(KeyCode::Key_W)) moveDir += dirF; 
            if (uis->isKeyPressed(KeyCode::Key_S)) moveDir -= dirF; 
            if (uis->isKeyPressed(KeyCode::Key_D)) moveDir += dirR; 
            if (uis->isKeyPressed(KeyCode::Key_A)) moveDir -= dirR; 
            moveDir = moveDir.normalized();

            if (uis->isKeyPressed(KeyCode::Key_LShift)) WalkSpeed *= runmultipler;

            moveDir = moveDir * WalkSpeed;


            bool jumping = uis->isKeyPressed(KeyCode::Key_Space);
            /*if (moveDir.x != 0 || moveDir.y != 0 || moveDir.z != 0 || jumping) {
                walk(moveDir, jumping);
            }*/
            walk(moveDir, jumping);
        }
};