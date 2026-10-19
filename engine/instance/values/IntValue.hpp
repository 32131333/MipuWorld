#pragma once

#include "BaseValue.hpp"

class IntValue : public BaseValue {
    int value = 0;
    public:
        IntValue() : BaseValue() {
            classNames.push_back("IntValue");

            setProperty(PropertyID::Name, "IntValue");

            PropertyData dat{};
            dat.ownableByPlayer = true;

            registerProperty(PropertyID::Value, &IntValue::value, dat);
        }
};