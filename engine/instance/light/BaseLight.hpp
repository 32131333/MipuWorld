#pragma once

#include "../Instance.hpp"
#include "../../structures/coords.hpp"
#include "../../packets.hpp"

class BaseLight : public Instance {
    public:
        CFrame absoluteTransform;

        CFrame cf{};
        Color4 color{255,255,255,255};
        float intensity = 1.0f;
        float radius = 10.0f;

        BaseLight() : Instance() {
            classNames.push_back("BaseLight");
            
            registerProperty(PropertyID::CFrame, &BaseLight::cf);
            registerProperty(PropertyID::Color, &BaseLight::color);
            registerProperty(PropertyID::Intensity, &BaseLight::intensity);
            registerProperty(PropertyID::Radius, &BaseLight::radius);
        }
};


class PointLight : public BaseLight {
    public:
        PointLight() : BaseLight() {
            classNames.push_back("PointLight");
            setProperty<std::string>(PropertyID::Name, "PointLight");
        }
};

class SpotLight : public BaseLight {
    public:
        float innercutoff = 0.9f;
        float outercutoff = 0.8f;

        SpotLight() : BaseLight() {
            classNames.push_back("SpotLight");
            setProperty<std::string>(PropertyID::Name, "SpotLight");

            registerProperty(PropertyID::InnerCutoff, &SpotLight::innercutoff);
            registerProperty(PropertyID::OuterCutoff, &SpotLight::outercutoff);
        }
};