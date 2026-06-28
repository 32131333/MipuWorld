#pragma once

#include <string>
#include <iostream>

#include "../Instance.hpp"
#include "../InstancePointer.hpp"
#include "../Character/CharacterManagerService.hpp"
#include "../../packets.hpp"

class Player : public Instance {
    public:
        float t = 0.0f;
        float i = false;
        Player() : Instance() {
            //className = "Player";
			classNames.push_back("Player");
            registerProperty(PropertyID::Character, InstancePointer::zero());
        }
        void CreateCharacter() {
            Instance* Root = this->getRoot();
            Instance* CMS = Root->findFirstChildWhichIsA("CharacterManagerService");
            Instance* World = Root->findFirstChildWhichIsA("World");

            if (!CMS || !World) return;

            SideInfo* si = this->whoami();
            if (si->Side!=1) return;

            auto& lastCharacter = std::get<InstancePointer>(getCorrectlyProperty(PropertyID::Character));
            if (lastCharacter.InstanceID > 0) {
                try {
                    Instance* i = lastCharacter.resolve<Instance>(this);
                    if (i) i->destroy(true);
                } catch (...) {}
            }

            CharacterManagerService* RealCMS = dynamic_cast<CharacterManagerService*>(CMS);

            Instance* Char = RealCMS->createRaw();
            Char->setNewOwner(this, true);
            World->appendChild(*Char);
            this->setProperty(PropertyID::Character, InstancePointer{ Char->InstanceID });
        }
        void update(float dt) override {
            Instance::update(dt);

            SideInfo* si = this->whoami();

            
            if (si->Side==1 && !i) {
                //std::cout << "[System] " << std::to_string(si->Side) << "," << std::to_string(t) << std::endl;
                t+=dt;
                if (t>=15) {
                    i = true;
                    this->CreateCharacter();
                }
            }
        }
};

class Players : public Instance {
    public:
        Players() : Instance() {
            //className = "Players";
			classNames.push_back("Players");
            setProperty(PropertyID::Name, "Players");

            destroyable = false; // Невозможно удалить этот экземпляр
		    saveable = false; // Невозможно сохранить ни при каких обстоятельствах
        }
};