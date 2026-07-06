#pragma once

#include "../Instance.hpp"



class Script : public Instance {
    public:
        Script() : Instance() {
			classNames.push_back("Script");
			setProperty("Name", std::string("Script"));

            registerProperty(PropertyID::BinaryOrText, BinaryOrText::zero());
            registerProperty(PropertyID::Enabled, true);
            registerProperty(PropertyID::Side, 0);
        }

        void update(float dt) override {
            Instance::update(dt);
        }
};