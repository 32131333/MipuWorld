#pragma once

#include "../Instance.hpp"
#include "../../structures/coords.hpp"
#include "../../structures/color.hpp"

class World : public Instance {
	protected:
		
	public:
		World() : Instance() {
			//className = "World";
			classNames.push_back("World");

			registerProperty(PropertyID::Gravity, Vec3{0, -9.81f, 0});
		}
		
};

class Lighting : public Instance {
	public:
		Lighting() : Instance() {
			classNames.push_back("Lighting");

			registerProperty(PropertyID::Time, 0.1f);
			registerProperty(PropertyID::Brightness, 1.0f); // Я не знаю, какая должна быть яркость, поэтому пускай будет 1
			
			// Свойства нативного неба
			registerProperty(PropertyID::SkyColor, Color4{135, 206, 235, 255}); // Вроде бы цвет неба

			registerProperty(PropertyID::FogEnabled, false);
			registerProperty(PropertyID::FogColor, Color4{135, 206, 235, 0}); // При нулевом альфа шейдер просто использует цвет неба
			registerProperty(PropertyID::FogStart, 10.0f);
			registerProperty(PropertyID::FogEnd, 500.0f);

			registerProperty(PropertyID::OutdoorAmbient, 0.45f);
			registerProperty(PropertyID::AmbientOcclusion, false);

			registerProperty(PropertyID::HorizonColor, Color4{200, 235, 255, 165});

			registerProperty(PropertyID::EnableWorldLight, true);
			registerProperty(PropertyID::WorldLightColor, Color4{255, 255, 255, 255});
			registerProperty(PropertyID::WorldLightHeadingDegrees, 0);

			registerProperty(PropertyID::DayCycle, true);
			registerProperty(PropertyID::SunEnabled, true);
			registerProperty(PropertyID::MorningOrMidnightHorizonColor, Color4{235, 84, 2});

			registerProperty(PropertyID::Shadows, false);
		}
};