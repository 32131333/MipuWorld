#pragma once

#include "BaseValue.hpp"

class StringValue : public BaseValue {
    std::string value = "";
    public:
        StringValue() : BaseValue() {
            classNames.push_back("StringValue");

            setProperty(PropertyID::Name, "StringValue");

            PropertyData dat{};
            dat.ownableByPlayer = true;

            registerProperty(PropertyID::Value, &StringValue::value, dat);
        }
};