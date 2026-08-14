#pragma once

#include "../Instance.hpp"
#include "../InstancePointer.hpp"

class ClientOutputOptions : public Instance {
    public:
        ClientOutputOptions() : Instance() {
            saveable = false;
            destroyable = false;

            classNames.push_back("ClientOutputOptions");

            registerProperty(PropertyID::Camera, InstancePointer::zero());
        }
};