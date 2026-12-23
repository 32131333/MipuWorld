#pragma once

#include "../Instance.hpp"

// Морфы, или ключи формв
class Morph : public Instance {
    public:
        Instance* _bindedWith = nullptr;


        int16_t index = 0;
        float value = 0.0f;
        //float valueend = 1.0f;

        Morph() : Instance() {
            classNames.push_back("Morph");

            setProperty(PropertyID::Name, "Morph");


            PropertyData dat{};
            dat.ownableByPlayer = true;

            registerProperty(PropertyID::Index, &Morph::index, dat); // Индекс морфа

            PropertyData dat1{};
            dat1.ownableByPlayer = true;

			registerProperty(PropertyID::Value, &Morph::value, dat1/*, &Morph::valueend*/); // Вес морфа
        }
};