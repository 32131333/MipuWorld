#pragma once

#include "Constraint.hpp"
#include "../part/BasePart.hpp"
#include "../Instance.hpp"
#include "../../packets.hpp"

#include <string>

class Weld : public Constraint {
    protected:
        BasePart* Part0 = nullptr;
        BasePart* Part1 = nullptr;
    public:
        void handleOnPropertyChange(PropertyID key, std::string whoami) {
            if (key == PropertyID::Part0) {
                Instance* game = this->getParentUntilIsA("Game");
                if (game == nullptr) return;

                if (Part0 != nullptr && Part0->isA("BasePart")) {
                    Part0->removeConstraint(this);
                }
                std::string Part0ID = std::get<std::string>(this->getCorrectlyProperty("Part0"));
                try {
                    Instance* iPart0 = &(game->getInstanceByID(Part0ID));
                    if (iPart0->isA("BasePart")) {
                        Part0 = dynamic_cast<BasePart*>(iPart0);
                        Part0->addConstraint(this);
                    }
                } catch(...) {}
            }
            if (key == PropertyID::Part1) {
                Instance* game = this->getParentUntilIsA("Game");
                if (game == nullptr) return;
                
                if (Part1 != nullptr && Part1->isA("BasePart")) {
                    Part1->removeConstraint(this);
                }
                std::string Part1ID = std::get<std::string>(this->getCorrectlyProperty("Part1"));
                try {
                    Instance* iPart1 = &(game->getInstanceByID(Part1ID));
                    if (iPart1->isA("BasePart")) {
                        Part1 = dynamic_cast<BasePart*>(iPart1);
                        Part1->addConstraint(this);
                    }
                } catch(...) {}
            }
        }

        BasePart* getPart0() {
            if (this->Part0 != nullptr) return this->Part0;
            this->handleOnPropertyChange(PropertyID::Part0, "recheck");
            return this->Part0;
        }
        BasePart* getPart1() {
            if (this->Part1 != nullptr) return this->Part1;
            this->handleOnPropertyChange(PropertyID::Part1, "recheck");
            return this->Part1;
        }

        Weld() : Constraint() {
			classNames.push_back("Weld");
            setProperty("Name", "Weld");

            registerProperty("Part0", "");
            registerProperty("Part1", "");

            this->onPropertyChanged.connect([this](PropertyID key, std::string whoami) {
                return this->handleOnPropertyChange(key, whoami);
            });
        }
};