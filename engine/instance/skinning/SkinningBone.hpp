#pragma once

#include "../Instance.hpp"
#include "../Transformable/Transformable.hpp"

class SkinningBone : public Transformable {
    public:
        int indice = 0;

        SkinningBone() : Transformable() {
            divideByHalf = false;

            classNames.push_back("SkinningBone");

            setProperty<std::string>(PropertyID::Name, "SkinningBone");

            registerProperty(PropertyID::Indice, &SkinningBone::indice); // id кости для меши

            // glm::mat4 mat = cf.toMat4();
            // mat = glm::scale(mat, ...); что-то там
            // Vec3 тоже надо превратить в glm::vec3
        }
};