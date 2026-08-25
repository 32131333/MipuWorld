#pragma once

#include "../Instance.hpp"

class SkinningBone : public Instance {
    public:
        SkinningBone() : Instance() {
            classNames.push_back("Bone");
            classNames.push_back("SkinningBone");

            setProperty(PropertyID::Name, "SkinningBone");

            registerProperty(PropertyID::CFrame, CFrame::zero()); // Впринципе сама по себе матрица преобразований
            registerProperty(PropertyID::Size, Vec3::zero()); // В CFrame при преобразовании в glm::mat4 не входит масштабирование
            registerProperty(PropertyID::Indice, 0); // id кости для меши

            // glm::mat4 mat = cf.toMat4();
            // mat = glm::scale(mat, ...); что-то там
            // Vec3 тоже надо превратить в glm::vec3
        }
};