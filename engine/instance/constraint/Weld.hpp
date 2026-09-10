#pragma once

#include "Constraint.hpp"
#include "../part/BasePart.hpp"
#include "../Instance.hpp"
#include "../InstancePointer.hpp"
#include "../../packets.hpp"

#include <string>

class Weld : public Constraint {
    protected:
        BasePart* Part0 = nullptr;
        BasePart* Part1 = nullptr;

        InstancePointer part0{0};
        InstancePointer part1{0};
    public:
        void handleOnPropertyChange(PropertyID key, std::string whoami) {
            if (key == PropertyID::Part0) {
                if (Part0 != nullptr && Part0->isA("BasePart")) {
                    Part0->removeConstraint(this);
                }
                
                Instance* iPart0 = part0.resolve();
                if (iPart0!=nullptr && iPart0->isA("BasePart")) {
                    Part0 = dynamic_cast<BasePart*>(iPart0);
                    Part0->addConstraint(this);
                }
            }
            if (key == PropertyID::Part1) {
                if (Part1 != nullptr && Part1->isA("BasePart")) {
                    Part1->removeConstraint(this);
                }

                
                Instance* iPart1 = part1.resolve();
                if (iPart1!=nullptr && iPart1->isA("BasePart")) {
                    Part1 = dynamic_cast<BasePart*>(iPart1);
                    Part1->addConstraint(this);
                }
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
            setProperty(PropertyID::Name, "Weld");

            registerProperty(PropertyID::Part0, &Weld::part0);
            registerProperty(PropertyID::Part1, &Weld::part1);

            this->onPropertyChanged.connect([this](PropertyID key, std::string whoami) {
                return this->handleOnPropertyChange(key, whoami);
            });
        }
};