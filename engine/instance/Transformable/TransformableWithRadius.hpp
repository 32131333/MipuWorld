#pragma once

#include "../Instance.hpp"

class Transformable : public Instance {
    protected:
        glm::mat4 cached{1.0f};
        bool shouldRecreate = true;
    public:
        Transformable() : Instance() {
            classNames.push_back("Transformable");
            registerProperty(PropertyID::CFrame, CFrame::zero(), PropertyData{ true, true });
            registerProperty(PropertyID::Radius, 1.0f);

            onPropertyLerping.connect([this](PropertyID key) {
                if (key == PropertyID::CFrame || key == PropertyID::Radius) {
                    shouldRecreate = true;
                }
            });
        }

        glm::mat4& getMatrix() {
            if (!shouldRecreate) return cached;
            else {
                const CFrame& cf = std::get<CFrame>(getCorrectlyProperty(PropertyID::CFrame));
                const float& radis = std::get<float>(getCorrectlyProperty(PropertyID::Radius));

                auto glmvec3scale = glm::vec3(radis, radis, radis);
                cached = glm::scale(cf.toMat4(), glmvec3scale);
                shouldRecreate = false;
                return cached;
            };
        }
};