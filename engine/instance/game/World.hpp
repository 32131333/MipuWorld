#pragma once

#include "../Instance.hpp"
#include "../../structures/coords.hpp"
#include "../../structures/color.hpp"

class World : public Instance {
	protected:
		
	public:
		Vec3 gravity{0, -9.81f, 0};

		World() : Instance() {
			//className = "World";
			classNames.push_back("World");
			setProperty<std::string>(PropertyID::Name, "World");

			registerProperty(PropertyID::Gravity, &World::gravity);
		}
		
};

class Lighting : public Instance {
	public:
		float time = 0.1f;
		float brightness = 1.0f;

		Color4 skycolor{135, 206, 232, 255};

		bool fogenabled = false;
		Color4 fogcolor{135, 206, 235, 0};
		float fogstart = 10.f;
		float fogend = 500.f;
		
		float ambientoutdoor = 0.45f;
		bool ambientocclusion = false;

		Color4 horizoncolor{200, 235, 255, 165};

		bool enableworldlight = true;
		Color4 worldlightcolor{255, 255, 255, 255};
		int worldlightheadingdegrees = 0;

		bool daycycle = true;
		bool sunenabled = true;

		Color4 morningormidnighthorizoncolor{235, 84, 2};

		bool shadows = false;

		bool bloom = false;



		Lighting() : Instance() {
			classNames.push_back("Lighting");
			setProperty<std::string>(PropertyID::Name, "Lighting");

			registerProperty(PropertyID::Time, &Lighting::time);
			registerProperty(PropertyID::Brightness, &Lighting::brightness); // Я не знаю, какая должна быть яркость, поэтому пускай будет 1
			
			// Свойства нативного неба
			registerProperty(PropertyID::SkyColor, &Lighting::skycolor); // Вроде бы цвет неба

			registerProperty(PropertyID::FogEnabled, &Lighting::fogenabled);
			registerProperty(PropertyID::FogColor, &Lighting::fogcolor); // При нулевом альфа шейдер просто использует цвет неба
			registerProperty(PropertyID::FogStart, &Lighting::fogstart);
			registerProperty(PropertyID::FogEnd, &Lighting::fogend);

			registerProperty(PropertyID::OutdoorAmbient, &Lighting::ambientoutdoor);
			registerProperty(PropertyID::AmbientOcclusion, &Lighting::ambientocclusion);

			registerProperty(PropertyID::HorizonColor, &Lighting::horizoncolor);

			registerProperty(PropertyID::EnableWorldLight, &Lighting::enableworldlight);
			registerProperty(PropertyID::WorldLightColor, &Lighting::worldlightcolor);
			registerProperty(PropertyID::WorldLightHeadingDegrees, &Lighting::worldlightheadingdegrees);

			registerProperty(PropertyID::DayCycle, &Lighting::daycycle);
			registerProperty(PropertyID::SunEnabled, &Lighting::sunenabled);
			registerProperty(PropertyID::MorningOrMidnightHorizonColor, &Lighting::morningormidnighthorizoncolor);

			registerProperty(PropertyID::Shadows, &Lighting::shadows);

			registerProperty(PropertyID::Bloom, &Lighting::bloom);
		}
};