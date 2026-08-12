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
    public:
        void handleOnPropertyChange(PropertyID key, std::string whoami) {
            if (key == PropertyID::Part0) {
                if (Part0 != nullptr && Part0->isA("BasePart")) {
                    Part0->removeConstraint(this);
                }
                InstancePointer& Part0ID = std::get<InstancePointer>(this->getCorrectlyProperty(PropertyID::Part0));
                
                Instance* iPart0 = Part0ID.resolve();
                if (iPart0!=nullptr && iPart0->isA("BasePart")) {
                    Part0 = dynamic_cast<BasePart*>(iPart0);
                    Part0->addConstraint(this);
                }
            }
            if (key == PropertyID::Part1) {
                if (Part1 != nullptr && Part1->isA("BasePart")) {
                    Part1->removeConstraint(this);
                }

                InstancePointer& Part1ID = std::get<InstancePointer>(this->getCorrectlyProperty(PropertyID::Part1));
                
                Instance* iPart1 = Part1ID.resolve();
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

            registerProperty(PropertyID::Part0, InstancePointer::zero());
            registerProperty(PropertyID::Part1, InstancePointer::zero());

            this->onPropertyChanged.connect([this](PropertyID key, std::string whoami) {
                return this->handleOnPropertyChange(key, whoami);
            });
        }
};