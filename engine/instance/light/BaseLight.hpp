#pragma once

#include "../Instance.hpp"
#include "../../structures/coords.hpp"
#include "../../packets.hpp"

class BaseLight : public Instance {
    public:
        Vec3 absolutePosition;
        BaseLight() : Instance() {
            classNames.push_back("BaseLight");
            
            registerProperty(PropertyID::Position, Vec3::zero());
            registerProperty(PropertyID::Color, Color4{255, 255, 255, 255});
            registerProperty(PropertyID::Intensity, 1.0f);
        }
};


class PointLight : public BaseLight {
    public:
        PointLight() : BaseLight() {
            classNames.push_back("PointLight");

            registerProperty(PropertyID::Radius, 10.0f);
        }
};

class SpotLight : public BaseLight {
    public:
        SpotLight() : BaseLight() {
            classNames.push_back("SpotLight");

            registerProperty(PropertyID::Radius, 10.0f);
            registerProperty(PropertyID::Direction, Rotation{0,0,0});
        }
};