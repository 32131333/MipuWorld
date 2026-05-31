#pragma once

#include "../Instance.hpp"
#include "../InstanceFactory.hpp"
#include "Character.hpp"

#include "../../structures/coords.hpp"
#include "../../structures/color.hpp"

#include <string>

class CharacterManagerService : public Instance {
    public:
        CharacterManagerService() : Instance() {
            classNames.push_back("CharacterManagerService");
            setProperty("Name", "CharacterManagerService");

            destroyable = false;
            saveable = false;
            local = true;
        }
        
        Instance* createRaw() {
            Instance* b = InstanceFactory::getInstance().create("Model");
            b->setProperty("Name", "MipuWorldRawCharacter");

            Character* c = new Character();
            b->appendChild(*c);

            Instance* p = InstanceFactory::getInstance().create("Part");
            p->setProperty("Name", "Root");
            p->setProperty("Size", Vec3{1.5f, 2.0f, 1.5f});
            p->setProperty("Shape", 3);
            p->setProperty("Emissive", 0.0f);
            p->setProperty("Color", Color4{255,255,255});
            p->setProperty("AngularFactor", Vec3{0.0f, 1.0f, 0.0f});
            p->setProperty("CFrame", CFrame{0.0f, 100.0f, 0.0f});
            b->appendChild(*p);

            b->setProperty("PrimaryPart", p->InstanceID);

            return b;
        }
};