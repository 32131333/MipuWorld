#pragma once

#include "../Instance.hpp"
#include "../InstanceFactory.hpp"
//#include "Character.hpp"

#include "../../structures/coords.hpp"
#include "../../structures/color.hpp"

#include <string>

class CharacterManagerService : public Instance {
    public:
        CharacterManagerService() : Instance() {
            classNames.push_back("CharacterManagerService");
            setProperty(PropertyID::Name, "CharacterManagerService");

            destroyable = false;
            saveable = false;
            local = true;
        }
        
        Instance* createRaw() {
            Instance* b = InstanceFactory::getInstance().create("Model");
            b->setProperty(PropertyID::Name, "MipuWorldRawCharacter");

            Instance* c = InstanceFactory::getInstance().create("Character");
            b->appendChild(c);

            // Проблема: Игрок не может взаимодействовать с объектами, которые сихнронизируются от него же(владеет / локальные)
            // Слишком слаб
            // Возможное решение - выдача персонажу примерной массы по-умолчанию
            constexpr float CharacterRootDefaultMass = 70.f * 1024.f; // гдето +- 70кг

            Instance* p = InstanceFactory::getInstance().create("Part");
            p->setProperty(PropertyID::Name, "Root");
            p->setProperty(PropertyID::Size, Vec3{1.5f, 2.0f, 1.5f});
            p->setProperty(PropertyID::Shape, 3);
            p->setProperty(PropertyID::Emissive, 0.0f);
            p->setProperty(PropertyID::Mass, CharacterRootDefaultMass);
            p->setProperty(PropertyID::Color, Color4{255,255,255});
            p->setProperty(PropertyID::AngularFactor, Vec3{0.0f, 1.0f, 0.0f});
            p->setProperty(PropertyID::CFrame, CFrame{0.0f, 100.0f, 0.0f});
            b->appendChild(p);

            b->setProperty(PropertyID::PrimaryPart, InstancePointer{p->InstanceID});

            return b;
        }
};