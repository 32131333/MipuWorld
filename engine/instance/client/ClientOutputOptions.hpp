#pragma once

#include "../Instance.hpp"
#include "../InstancePointer.hpp"

class ClientOutputOptions : public Instance {
    public:
        InstancePointer camera{0};

        ClientOutputOptions() : Instance() {
            saveable = false;
            destroyable = false;

            classNames.push_back("ClientOutputOptions");

            registerProperty(PropertyID::Camera, &ClientOutputOptions::camera);
        }
};