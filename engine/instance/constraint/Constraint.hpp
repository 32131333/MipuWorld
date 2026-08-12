#pragma once

#include "../Instance.hpp"

#include <string>

class Constraint : public Instance {
    public:
        Constraint() : Instance() {
			classNames.push_back("Constraint");
            setProperty(PropertyID::Name, "Constraint");
        }
};