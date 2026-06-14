#pragma once

#include "../Instance.hpp"
#include "../../structures/coords.hpp"
#include "../../packets.hpp"

class BaseLight : public Instance {
    public:
        CFrame absoluteTransform;
        BaseLight() : Instance() {
            classNames.push_back("BaseLight");
            
            registerProperty(PropertyID::CFrame, CFrame::zero());
            registerProperty(PropertyID::Color, Color4{255, 255, 255, 255});
            registerProperty(PropertyID::Intensity, 1.0f);
            registerProperty(PropertyID::Radius, 10.0f);
        }
};


class PointLight : public BaseLight {
    public:
        PointLight() : BaseLight() {
            classNames.push_back("PointLight");
        }
};

class SpotLight : public BaseLight {
    public:
        SpotLight() : BaseLight() {
            classNames.push_back("SpotLight");

            registerProperty(PropertyID::InnerCutoff, 0.9f);
            registerProperty(PropertyID::OuterCutoff, 0.8f);
        }
};