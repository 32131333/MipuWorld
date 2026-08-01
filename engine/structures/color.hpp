#pragma once

#include <string>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <cstdint>

struct Color4 {
	uint8_t r = 0, g = 0, b = 0, a = 255; // 0-255
	
	Color4 fromFloat(float r, float g, float b, float a = 1) const {
		return { 
			static_cast<uint8_t>(std::round(r * 255.0f)), 
			static_cast<uint8_t>(std::round(g * 255.0f)), 
			static_cast<uint8_t>(std::round(b * 255.0f)), 
			static_cast<uint8_t>(std::round(a * 255.0f)) 
		};
	};

	std::string toHEXString() const {
    	char buf[10];
    	if (a < 255) {
        	std::snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", r, g, b, a);
    	} else {
        	std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", r, g, b);
    	}
    	return std::string(buf);
	}
	
	static Color4 fromHEXString(const std::string& str) {
		if (str.empty() || str[0] != '#') return {0, 0, 0, 255};

		uint8_t r = 0, g = 0, b = 0, a = 255;
		try {
			if (str.length() >= 7) { // Формат #RRGGBB
				r = std::stoi(str.substr(1, 2), nullptr, 16);
				g = std::stoi(str.substr(3, 2), nullptr, 16);
				b = std::stoi(str.substr(5, 2), nullptr, 16);
			}
			if (str.length() >= 9) { // Формат #RRGGBBAA
				a = std::stoi(str.substr(7, 2), nullptr, 16);
			}
		} catch (...) {
			// Если прилетел мусор, возвращаем черный
			return {0, 0, 0, 255};
		}
		return {r, g, b, a};
	}

	Color4 operator*(const float& d) const {
		return {
			static_cast<uint8_t>(std::round(r*d)),
			static_cast<uint8_t>(std::round(g*d)),
			static_cast<uint8_t>(std::round(b*d)),
			static_cast<uint8_t>(std::round(a*d))
		};
	}

	Color4 operator+(const Color4& o) const {
		return {
			static_cast<uint8_t>(r+o.r),
			static_cast<uint8_t>(g+o.g),
			static_cast<uint8_t>(b+o.b),
			static_cast<uint8_t>(a+o.a)
		};
	}

	Color4 operator-(const Color4& o) const {
		return { 
			static_cast<uint8_t>(r-o.r),
			static_cast<uint8_t>(g-o.g),
			static_cast<uint8_t>(b-o.b),
			static_cast<uint8_t>(a-o.a)
		};
	}

	Color4 lerp(const Color4& o, const float& k) const {
		return (*this) + (o-(*this))*k;
	}

	bool operator==(const Color4& o) const {
		return (
			r==o.r
			&&
			g==o.g
			&&
			b==o.b
			&&
			a==o.a
		);
	}

	static Color4 zero() { return { 0, 0, 0, 255 }; };
};