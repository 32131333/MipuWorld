#pragma once

#include "../Instance.hpp"

class BaseValue : public Instance {
    public:
        Signal<> onValue;
        BaseValue() : Instance() {
            classNames.push_back("BaseValue");

            onPropertyChanged.connect([this](PropertyID key, const std::string& whoami) {
                if (key == PropertyID::Value) {
                    onValue.fire();
                }
            });

            registerSignal("onValue", static_cast<SoRawSignal*>(&onValue));
        }
};