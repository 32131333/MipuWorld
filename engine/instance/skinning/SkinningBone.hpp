#pragma once

#include "../Instance.hpp"
#include "../Transformable/Transformable.hpp"

class SkinningBone : public Transformable {
    public:
        Instance* _bindedWith = nullptr;

        int16_t indice = 0;

        SkinningBone() : Transformable() {
            divideByHalf = false;

            classNames.push_back("SkinningBone");

            setProperty(PropertyID::Name, "SkinningBone");

            PropertyData dat{};
            dat.ownableByPlayer = true;

            registerProperty(PropertyID::Indice, &SkinningBone::indice, dat); // id кости для меши

			auto& c = getPropertyData(PropertyID::CFrame);
			c.ownableByPlayer = true;
            auto& c1 = getPropertyData(PropertyID::Size);
			c1.ownableByPlayer = true;
            
            // glm::mat4 mat = cf.toMat4();
            // mat = glm::scale(mat, ...); что-то там
            // Vec3 тоже надо превратить в glm::vec3
        }
};