#pragma once

#include "BaseValue.hpp"

class FloatValue : public BaseValue {
    float value = 0.0f;
    public:
        FloatValue() : BaseValue() {
            classNames.push_back("FloatValue");

            setProperty(PropertyID::Name, "FloatValue");

            PropertyData dat{};
            dat.ownableByPlayer = true;

            registerProperty(PropertyID::Value, &FloatValue::value, dat);
        }
};