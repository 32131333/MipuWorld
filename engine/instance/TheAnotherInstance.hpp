#pragma once

#include "Instance.hpp"
#include <string>

#include "../structures/coords.hpp"


class TheAnotherInstance : public Instance {
	public:
		/*int t = 0;
		Vec3 d{ 25.f, 52.f, 0.33333f }*5;*/
		

		TheAnotherInstance() : Instance() {
			//className = "TheAnotherInstance";
			classNames.push_back("TheAnotherInstance");
			
			//registerProperty("Tick", 0);
			//registerProperty("dasdas", std::string("авбаовабвовбоб"));
			//registerProperty("dasdas", Vec3);
			setProperty(PropertyID::Name, std::string("TheAnotherInstance"));
		}
		/*void addTick(int t) {
			this->setProperty(PropertyID::Tick, std::get<int>((*this)["Tick"]) + t);
		}*/
};
