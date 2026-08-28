#pragma once

#include "../Instance.hpp"

class Transformable : public Instance {
    protected:
        glm::mat4 cached{1.0f};
        bool shouldRecreate = true;
        bool divideByHalf = true;
    public:
        Transformable() : Instance() {
            classNames.push_back("Transformable");
            registerProperty(PropertyID::CFrame, CFrame::zero(), PropertyData{ true, true });
            registerProperty(PropertyID::Size, Vec3{1.0f, 1.0f, 1.0f});

            onPropertyLerping.connect([this](PropertyID key) {
                if (key == PropertyID::CFrame || key == PropertyID::Size) {
                    shouldRecreate = true;
                }
            });
        }

        glm::mat4& getMatrix() {
            if (!shouldRecreate) return cached;
            else {
                const CFrame& cf = std::get<CFrame>(getCorrectlyProperty(PropertyID::CFrame));
                const Vec3& scale = std::get<Vec3>(getCorrectlyProperty(PropertyID::Size));

                auto glmvec3scale = divideByHalf ? glm::vec3(scale.x/2, scale.y/2, scale.z/2) : glm::vec3(scale.x, scale.y, scale.z);
                cached = glm::scale(cf.toMat4(), glmvec3scale);
                shouldRecreate = false;
                return cached;
            };
        }
};