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

			registerProperty("Gravity", Vec3{0, -9.81f, 0});
		}
		
};

class Lighting : public Instance {
	public:
		Lighting() : Instance() {
			//className = "Lighting";
			classNames.push_back("Lighting");

			registerProperty("Time", 0.1f);
			registerProperty("Brightness", 1.0f); // Я не знаю, какая должна быть яркость, поэтому пускай будет 1
			
			// Свойства нативного неба
			registerProperty("SkyColor", Color4{135, 206, 235, 255}); // Вроде бы цвет неба
			// Вроде бы пока все :<

			registerProperty("FogEnabled", false);
			registerProperty("FogColor", Color4{135, 206, 235, 0}); // При нулевом альфа шейдер просто использует цвет неба
			registerProperty("FogStart", 10.0f);
			registerProperty("FogEnd", 500.0f);

			registerProperty("OutdoorAmbient", 0.45f);
			registerProperty("AmbientOcclusion", false);

			registerProperty("HorizonColor", Color4{200, 235, 255, 165});

			registerProperty("EnableWorldLight", true);
			registerProperty("WorldLightColor", Color4{255, 255, 255, 255});
			registerProperty("WorldLightHeadingDegrees", 0);

			registerProperty(PropertyID::DayCycle, true);
			registerProperty(PropertyID::SunEnabled, true);
			registerProperty(PropertyID::MorningOrMidnightHorizonColor, Color4{235, 84, 2});
			/*registerProperty("SkyTopColor", Color4{135, 206, 235, 255});
			registerProperty("SkyHorizonColor", Color4{255, 137, 33, 255});
			registerProperty("SkyBottomColor", Color4{102, 86, 71, 255});

			registerProperty("UseGradientSky", true);*/
		}
};