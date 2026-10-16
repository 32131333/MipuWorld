#pragma once

#include "../Instance.hpp"

class Transformable : public Instance {
    protected:
        glm::mat4 cached{1.0f};
        bool divideByHalf = true;
    public:
        bool shouldRecreate = true;
        
        CFrame cf = CFrame::zero();
        CFrame cfnl = CFrame::zero();
        Vec3 size = Vec3{1.0f, 1.0f, 1.0f};

        Transformable() : Instance() {
            classNames.push_back("Transformable");

            registerProperty(PropertyID::CFrame, &Transformable::cf, PropertyData{}, &Transformable::cfnl);
            registerProperty(PropertyID::Size, &Transformable::size);

            onPropertyLerping.connect([this](PropertyID key) {
                if (key == PropertyID::CFrame || key == PropertyID::Size) {
                    shouldRecreate = true;
                }
            });
        }

        glm::mat4& getMatrix() {
            if (!shouldRecreate) return cached;
            else {
                auto glmvec3scale = divideByHalf ? glm::vec3(size.x/2, size.y/2, size.z/2) : glm::vec3(size.x, size.y, size.z);
                
                cached = glm::scale(cf.toMat4(), glmvec3scale);
                shouldRecreate = false;
                return cached;
            };
        }
};