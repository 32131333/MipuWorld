#pragma once
#include <string>
#include <numbers>
#include <cmath>
#include <cstdint>

#define GLM_ENABLE_EXPERIMENTAL
#define GLM_FORCE_INTRINSICS
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#define GLM_FORCE_INLINE


/*
Макрос GLM_FORCE_INTRINSICS сам определяет то, что лучше использовать

#if defined(ARCH_X86_64)
	#define GLM_FORCE_AVX2
#elif defined(ARCH_ARM64)
	#define GLM_FORCE_NEON
#endif

#define GLM_FORCE_XYZW_ONLY
*/

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/string_cast.hpp>

static constexpr float deg2rad = std::numbers::pi_v<float>/180.0f;
static constexpr float rad2deg = 180.0f / std::numbers::pi_v<float>;
// lerp > Result = Start + (End - Start) * t

float normalizeAngle(float target) {
    while (target > 180) target -= 360;
    while (target < -180) target += 360;
    return target;
}
float lerpAngle(float from, float to, float t) {
    float difference = to - from;

    while (difference < -180.0f) difference += 360.0f;
    while (difference >  180.0f) difference -= 360.0f;
    
    return from + difference * t;
}


// Кватернионы


struct Rotation {
	float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;

	Rotation() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
	Rotation(float _x, float _y, float _z, float _w) : x(_x), y(_y), z(_z), w(_w) {}

	// Из Эйлера XYZ
	// Радианы
    static Rotation fromEulerXYZ(float pitch = 0.0f, float yaw = 0.0f, float roll = 0.0f) {
        float cx = std::cos(pitch * 0.5f);
        float sx = std::sin(pitch * 0.5f);
        float cy = std::cos(yaw * 0.5f);
        float sy = std::sin(yaw * 0.5f);
        float cz = std::cos(roll * 0.5f);
        float sz = std::sin(roll * 0.5f);

        return {
            sx * cy * cz - cx * sy * sz, // x
            cx * sy * cz + sx * cy * sz, // y
            cx * cy * sz - sx * sy * cz, // z
            cx * cy * cz + sx * sy * sz  // w
        };
    }

	// Из углой Эйлера по XYZ в градусах
	Rotation(float pitch, float yaw, float roll) {
        float cx = std::cos(pitch * deg2rad * 0.5f);
        float sx = std::sin(pitch * deg2rad * 0.5f);
        float cy = std::cos(yaw * deg2rad * 0.5f);
        float sy = std::sin(yaw * deg2rad * 0.5f);
        float cz = std::cos(roll * deg2rad * 0.5f);
        float sz = std::sin(roll * deg2rad * 0.5f);

         
        x = sx * cy * cz - cx * sy * sz;
		y = cx * sy * cz + sx * cy * sz;
        z = cx * cy * sz - sx * sy * cz;
        w = cx * cy * cz + sx * sy * sz;
	}

	glm::quat toQuat() const {
		return glm::quat(w, x, y, z);
	}

	std::string toString() const {
		return std::string("r:") + "q,"
			+ std::to_string(x) + ","
			+ std::to_string(y) + ","
			+ std::to_string(z) + ","
			+ std::to_string(w);
	}
	
	static Rotation fromString(const std::string& s) {
		if (!s.starts_with("r:")) return zero();
    
		std::string data = s.substr(2);

		bool fromQuat = data.starts_with("q,");
		if (fromQuat) data = data.substr(2);

		std::stringstream ss(data);
		std::string item;
		std::vector<float> coords;

		while (std::getline(ss, item, ',')) {
			coords.push_back(std::stof(item));
		}

		if (!fromQuat) {
			if (coords.size() >= 3) {
				return { coords[0], coords[1], coords[2] };
			}
		}
		else {
			if (coords.size() >= 4) {
				return { coords[0], coords[1], coords[2], coords[3] };
			}
		}
		return zero();
	}

float length() const {
	return std::sqrt(x*x + y*y + z*z + w*w);
}

// Нормализация текущего объекта
    Rotation& normalize() {
        float len = length();

        // Защита от деления на ноль (если кватернион нулевой, сбрасываем в identity)
        if (len < 1e-6f) {
            *this = zero();
            return *this;
        }

        float invLen = 1.0f / len;
        x *= invLen;
        y *= invLen;
        z *= invLen;
        w *= invLen;

        return *this;
    }

    // Возврат нормализованной копии без изменения оригинала
    Rotation normalized() const {
        Rotation q = *this;
        q.normalize();
        return q;
    }

Rotation slerp(Rotation q2, float t) const {
    // 1. Скалярное произведение
    float dot = x * q2.x + y * q2.y + z * q2.z + w * q2.w;

    // 2. Выбираем кратчайший путь на 4D-сфере
    if (dot < 0.0f) {
        q2 = {-q2.x, -q2.y, -q2.z, -q2.w};
        dot = -dot;
    }

    // 3. Если кватернионы очень близки, используем Lerp с нормализацией
    if (dot > 0.9995f) {
        Rotation res = {
            x + t * (q2.x - x),
            y + t * (q2.y - y),
            z + t * (q2.z - z),
            w + t * (q2.w - w)
        };
        return res.normalize();
    }

    // Защита от выхода за границы [-1.0, 1.0] из-за погрешности float
    dot = std::clamp(dot, -1.0f, 1.0f);

    float theta_0 = std::acos(dot);
    float theta = theta_0 * t;
    float sin_theta_0 = std::sin(theta_0);
    float sin_theta = std::sin(theta);

    float s0 = std::cos(theta) - dot * sin_theta / sin_theta_0;
    float s1 = sin_theta / sin_theta_0;

    // ИСПРАВЛЕНО: s1 умножаем на компоненты q2, а не на текущие (x, y, z, w)
    Rotation res = {
        (s0 * x) + (s1 * q2.x),
        (s0 * y) + (s1 * q2.y),
        (s0 * z) + (s1 * q2.z),
        (s0 * w) + (s1 * q2.w)
    };

    // Нормализуем результат для устранения накопленной погрешности float
    return res.normalize();
}
	Rotation lerp(const Rotation& r2, float t) const {
		return slerp(r2, t);
	}
// Поворот 'o', за которым следует поворот 'this' (или наоборот, в зависимости от конвенции)
Rotation operator*(const Rotation& o) const {
    return {
        w * o.x + x * o.w + y * o.z - z * o.y, // X
        w * o.y - x * o.z + y * o.w + z * o.x, // Y
        w * o.z + x * o.y - y * o.x + z * o.w, // Z
        w * o.w - x * o.x - y * o.y - z * o.z  // W
    };
}
	Rotation operator*(float f) const {
    	return Rotation::slerp(Rotation::zero(), f);
	}
	// Инверсия (для нормализованного кватерниона)
	Rotation inverse() const {
    	return {-x, -y, -z, w};
	}

	Rotation operator-(const Rotation& target) const {
    	return *this * this->inverse();
	}
	Rotation operator+(const Rotation& o) const {
		return *this * o;
	}

	bool operator==(const Rotation& r2) const {
		return (
			x==r2.x
			&&
			y==r2.y
			&&
			z==r2.z
			&&
			w==r2.w
		);
	}

	static Rotation zero() {
		return {};
	}	
};





// Углы Эйлера XYZ
/*
struct Rotation {
	float pitch = 0, yaw = 0, roll = 0; 
	
	std::string toString() const { return "r:"+std::to_string(pitch)+","+std::to_string(yaw)+","+std::to_string(roll); }

	Rotation operator-(const Rotation& o) const {
    	return {
        	normalizeAngle(pitch - o.pitch),
        	normalizeAngle(yaw - o.yaw),
        	normalizeAngle(roll - o.roll)
    	};
	}
	Rotation operator+(const Rotation& o) const {
    	return {
        	normalizeAngle(pitch + o.pitch),
        	normalizeAngle(yaw + o.yaw),
        	normalizeAngle(roll + o.roll)
    	};
	}

	Rotation lerp(const Rotation& o, float t) const {
		return {
	        lerpAngle(pitch, o.pitch, t),
    	    lerpAngle(yaw,   o.yaw,   t),
        	lerpAngle(roll,  o.roll,  t)
		};
	}

	Rotation operator*(float d) const {
		return {
			normalizeAngle(pitch * d),
        	normalizeAngle(yaw * d),
        	normalizeAngle(roll * d)
		};
	}

	bool operator==(const Rotation& o ) const {
		return (
			pitch == o.pitch
			&&
			yaw == o.yaw
			&&
			roll == o.roll
		);
	}

	static Rotation fromString(const std::string& s) { // Логика не меняется, поэтому оставлю то, что предлагал чат-ассистент
		if (!s.starts_with("r:")) return {0,0,0};
    
		std::string data = s.substr(2);
		std::stringstream ss(data);
		std::string item;
		std::vector<float> coords;

		while (std::getline(ss, item, ',')) {
			coords.push_back(std::stof(item));
		}

		if (coords.size() >= 3) {
			return { coords[0], coords[1], coords[2] };
		}
		return {0,0,0};
	}
};
*/

struct Vec3 {
    float x = 0, y = 0, z = 0;

    Vec3 operator+(const Vec3& o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vec3 operator*(float s)       const { return {x*s, y*s, z*s}; }

    Vec3& operator+=(const Vec3& other) {
    	x += other.x;
    	y += other.y;
    	z += other.z;
    	return *this;
	}

	Vec3& operator-=(const Vec3& other) {
    	x -= other.x;
    	y -= other.y;
    	z -= other.z;
    	return *this;
	}

	Vec3& operator*=(float s) {
    	x *= s;
    	y *= s;
    	z *= s;
    	return *this;
	}

	bool operator==(const Vec3& o) const {
		return (
			x == o.x
			&&
			y == o.y
			&&
			z == o.z
		);
	}
	
	Vec3 lerp(const Vec3& o, const float& k) const {
		return (*this) + (o-(*this))*k;
	}

	/*bool operator==(const Vec3& o) const {
    	return (x == o.x && y == o.y && z == o.z);
	}

	bool operator==(const std::string& o) const {
    	Vec3 other = Vec3::fromString(o);
	    return (*this == other);
	}*/

	std::string toString() const { return "v:"+std::to_string(x)+","+std::to_string(y)+","+std::to_string(z); } // Добавил этот вызов для теста
	static Vec3 fromString(const std::string& s) {
		if (!s.starts_with("v:")) return {0,0,0};
    
		// Убираем "v:"
		std::string data = s.substr(2); 
		std::stringstream ss(data);
		std::string item;
		std::vector<float> coords;

		// Разбиваем по запятой
		while (std::getline(ss, item, ',')) {
			coords.push_back(std::stof(item));
		}

		if (coords.size() >= 3) {
			return { coords[0], coords[1], coords[2] };
		}
		return {0,0,0};
	}

    float dot  (const Vec3& o) const { return x*o.x + y*o.y + z*o.z; }
    Vec3  cross(const Vec3& o) const {
        return { y*o.z - z*o.y, z*o.x - x*o.z, x*o.y - y*o.x };
    }
    float lengthSq() const { return x*x + y*y + z*z; }
    float length()   const { return std::sqrt(lengthSq()); }
    Vec3  normalized() const {
        float l = length();
        return l > 0 ? Vec3{x/l, y/l, z/l} : *this;
    }

	/*Vec3 getForwardVector(Rotation rot) const {
		float pitchRad = rot.pitch * deg2rad;
    	float yawRad = rot.yaw * deg2rad;

		return {
			cosf(pitchRad) * sinf(yawRad),
			-sinf(pitchRad),
			cosf(pitchRad) * cosf(yawRad)
		};
	}*/

	/*static Vec3 fromRotation(Rotation rot) {
		float fx = sin(rot.yaw * deg2rad) * cos(rot.pitch * deg2rad);
		float fy = -sin(rot.pitch * deg2rad);
		float fz = cos(rot.yaw * deg2rad) * cos(rot.pitch * deg2rad);

		return { fx, fy, fz };
	}*/

    static Vec3 zero()   { return {0,0,0}; }
    static Vec3 up()     { return {0,1,0}; }
    static Vec3 right()  { return {1,0,0}; }
    static Vec3 forward(){ return {0,0,-1}; }
};


// Coordinate Frame
// В духе Roblox
struct CFrame {
    Vec3     position;
    Rotation rotation;

	CFrame() = default; 

	CFrame(float x, float y, float z) : position(x, y, z) {}
	CFrame(float x, float y, float z, float rx, float ry, float rz) : position(x, y, z), rotation(rx, ry, rz)  {}
	CFrame(float x, float y, float z, float rx, float ry, float rz, float rw) : position(x, y, z), rotation(rx, ry, rz, rw)  {}

	CFrame(float x, float y, float z, const Rotation& rot) : position(x, y, z), rotation(rot) {}

	CFrame(const Vec3& v) : position(v), rotation(0, 0, 0) {}
	CFrame(const Vec3& pos, const Rotation& rot) : position(pos), rotation(rot) {}

	std::string toString() const {
		return "cf:"+
			std::to_string(position.x)+","+std::to_string(position.y)+","+std::to_string(position.z)
			+";"+
			"q,"+std::to_string(rotation.x)+","+std::to_string(rotation.y)+","+std::to_string(rotation.z)+","+std::to_string(rotation.w)
			;
	}

	CFrame lerp(const CFrame& o, float t) const {
    	return {
        	position.lerp(o.position, t),
        	rotation.slerp(o.rotation, t)
    	};
	}

	CFrame operator-(const CFrame& o) const {
		return {
			position-o.position,
			rotation-o.rotation
		};
	}

	CFrame operator+(const CFrame& o) const {
		return {
			position+o.position,
			rotation+o.rotation
		};
	}

	float length() const {
		return position.length();
	}

	bool operator==(const CFrame& o) const {
		return (
			position == o.position
			&&
			rotation == o.rotation
		);
	}

	static CFrame fromString(const std::string& s) {
        if (!s.starts_with("cf:")) return CFrame::zero();
        
        std::string data = s.substr(3);
        size_t sep = data.find(';');
        
        if (sep == std::string::npos) return CFrame::zero();

        // Извлекаем части и добавляем нужные префиксы для вложенных парсеров
        std::string posPart = "v:" + data.substr(0, sep);
        std::string rotPart = "r:" + data.substr(sep + 1); // Используем "r:", так как это логичнее для Rotation

        return {
            Vec3::fromString(posPart),
            Rotation::fromString(rotPart)
        };
    }

	static CFrame from(const Rotation& rot) { return {{0, 0, 0}, rot}; }
	static CFrame from(const Vec3& v) { return {v, {0, 0, 0}}; }

	glm::mat4 toMat4() const {
		/*glm::mat4 m(1.0f);
    	m = glm::translate(m, glm::vec3(position.x, position.y, position.z));
    	
    	m = glm::rotate(m, glm::radians(rotation.roll),  glm::vec3(0, 0, 1)); // Z
        m = glm::rotate(m, glm::radians(rotation.yaw),   glm::vec3(0, 1, 0)); // Y
        m = glm::rotate(m, glm::radians(rotation.pitch), glm::vec3(1, 0, 0)); // X
        return m;*/
		glm::mat4 translateM = glm::translate(glm::mat4(1.0f), glm::vec3(position.x, position.y, position.z));
		glm::mat4 rotationM = glm::mat4_cast(rotation.toQuat());
		return translateM*rotationM;
	}

	CFrame operator*(float f) const {
		return {
			position*f,
			rotation*f
		};
	}

	CFrame operator*(const CFrame& anoth) const {
		glm::mat4 f = this->toMat4();
		glm::mat4 s = anoth.toMat4();

		glm::mat4 r = f * s;

		glm::vec3 pos = glm::vec3(r[3]);

		glm::mat3 rotMatrix = glm::mat3(r);
		
		float p, y, r_deg;
        glm::extractEulerAngleXYZ(r, p, y, r_deg); 

		return {
			{
				pos.x,
				pos.y,
				pos.z
			},
        	{ 
            	glm::degrees(p),
            	glm::degrees(y), 
            	glm::degrees(r_deg) 
        	}
		};
	}

	CFrame operator*(const Vec3& v) const {
    	glm::mat4 m = this->toMat4();
    	glm::vec4 localPos(v.x, v.y, v.z, 1.0f);
    	glm::vec4 worldPos = m * localPos;
    	return {
        	{ worldPos.x, worldPos.y, worldPos.z },
        	this->rotation
    	};
	}
	
	CFrame operator*(const Rotation& r) const {
		return (*this)*CFrame::from(r);
	}


    static CFrame identity() { return {}; }
	static CFrame zero() { return { {0, 0, 0}, {0, 0, 0} }; }
    static CFrame at(float x, float y, float z) { return {{x,y,z}, {}}; }
};