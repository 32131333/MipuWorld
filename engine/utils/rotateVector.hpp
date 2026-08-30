#pragma once
#include "../structures/coords.hpp"

// Поворот вектора v кватернионом q: v' = q * v * q^-1
Vec3 rotateVector(const Rotation& q, const Vec3& v) {
    Vec3 u{q.x, q.y, q.z};
    float s = q.w;

    // u.cross(v)
    Vec3 cross1{ u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x };
    // u.cross(cross1)
    Vec3 cross2{ u.y * cross1.z - u.z * cross1.y, u.z * cross1.x - u.x * cross1.z, u.x * cross1.y - u.y * cross1.x };

    return {
        v.x + 2.0f * (s * cross1.x + cross2.x),
        v.y + 2.0f * (s * cross1.y + cross2.y),
        v.z + 2.0f * (s * cross1.z + cross2.z)
    };
}