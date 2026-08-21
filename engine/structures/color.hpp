#pragma once

#include <string>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <cstdint>


/*

Переход из 8-битных каналов в 32-битные float

Причины:
1. Сокращение тактов процессора. Для передачи в шейдеры нужно делить все каналы на 255
 - И это происходит на каждом сущности для передачи цветов
2. Деление на 255.0f. Оптимизатор может заменить явное деление на умножение(что легче даётся компьютеру). Но это даёт мало толку
 - Деление целого заставляет программу преобразовывать типы
3. Прямая передача в шейдеры
 - Можно передать без каких-нибудь перевращений
4. Независимость от размера цветов. Хотя это мало влияет на поддержку HDR, ведь всю работу чаще всего делают шейдеры
5. Современность. В нынешние дни сокращать размеры каналов практически не имеет смысла. Разница лишь в несколько сотен килобайт.
 - Задачи с float делаются практически в один такт
6. И опять шейдеры
 - Шейдеры обычно используют дробные для всех каналов
 - Оставание только на 256-цветах просто задерживает кроссплатформенность

Проблемы:
1. Сетевая. Теперь нужно передавать больше байтов
2. Хранительная. Но в JSON думаю можно оставить классические HEX-цвета и ColorFloat

*/



struct Color4 {
	//uint8_t r = 0, g = 0, b = 0, a = 255; // 0-255
	float r, g, b, a;

	bool fromBytes = false;
	// Оптимизация:
	// Если известно, что цвет пришёл из классического целочисленного формата(до 256),
	// впринципе по сети можно передать в байтах

	
	// Константа для упрощения операций. В итоговой программе попадёт только результат вычисления
	// Компьютеру легче умножать, чем делить
	// Хотя оптимизатор и заменяет, но оптмизация может быть отключена
	static constexpr float DivisionBy255 = 1.0f / 255.0f;

	Color4() : r(0.0f), g(0.0f), b(0.0f), a(1.0f) {}
	Color4(uint8_t br, uint8_t bg, uint8_t bb, uint8_t ba) {
		r = static_cast<float>(br) * DivisionBy255;
		g = static_cast<float>(bg) * DivisionBy255;
		b = static_cast<float>(bb) * DivisionBy255;
		a = static_cast<float>(ba) * DivisionBy255;
		fromBytes = true;
	};

	Color4(uint8_t br, uint8_t bg, uint8_t bb) {
		r = static_cast<float>(br) * DivisionBy255;
		g = static_cast<float>(bg) * DivisionBy255;
		b = static_cast<float>(bb) * DivisionBy255;
		a = 1.0;
		fromBytes = true;
	};

	/*Color4(float _r, float _g, float _b, float _a) : r(_r), g(_g), b(_b), a(_a) {}
	Color4(float _r, float _g, float _b) : r(_r), g(_g), b(_b), a(1.0f) {}*/
	static Color4 fromFloats(float _r, float _g, float _b, float _a = 1.0f) {
		Color4 result{};
		result.r = _r;
		result.g = _g;
		result.b = _b;
		result.a = _a;

		return result;
	};

	bool transparent() const {
		return a < 1.0f;
	}

	void toBytes(uint8_t& br, uint8_t& bg, uint8_t& bb, uint8_t& ba) const {
		br = static_cast<uint8_t>(std::round(r * 255));
		bg = static_cast<uint8_t>(std::round(g * 255));
		bb = static_cast<uint8_t>(std::round(b * 255));
		ba = static_cast<uint8_t>(std::round(a * 255));
	}

	void copy(float (&t)[4]) const {
		t[0] = r;
		t[1] = g;
		t[2] = b;
		t[3] = a;
	}
	
	std::string toFloatTypeString() const {
		return "colfloat:"+
				std::to_string(r) + ","
				+
				std::to_string(g) + ","
				+
				std::to_string(b) + ","
				+
				std::to_string(a);
	}

	static Color4 fromFloatTypeString(const std::string& s) {
		if (!s.starts_with("colfloat:")) return Color4::zero();

		std::string data = s.substr(9); 
		std::stringstream ss(data);
		std::string item;
		std::vector<float> coords;

		while (std::getline(ss, item, ',')) {
			coords.push_back(std::stof(item));
		}

		if (coords.size() >= 4) {
			return Color4::fromFloats( coords[0], coords[1], coords[2], coords[3] );
		}
		return Color4::zero();
	}

	std::string toHEXString() const {
		uint8_t br, bg, bb, ba;
		toBytes(br, bg, bb, ba);

    	char buf[10];
    	if (a < 255) {
        	std::snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", br, bg, bb, ba);
    	} else {
        	std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", br, bg, bb, ba);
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
		return Color4::fromFloats(
			r*d,
			g*d,
			b*d,
			a*d
		);
	}

	Color4 operator+(const Color4& o) const {
		return Color4::fromFloats(
			r+o.r,
			g+o.g,
			b+o.b,
			a+o.a
		);
	}

	Color4 operator-(const Color4& o) const {
		return Color4::fromFloats(
			r-o.r,
			g-o.g,
			b-o.b,
			a-o.a
		);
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