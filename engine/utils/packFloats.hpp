#pragma once

#include <cstdint>
#include <algorithm>

float packFloats(float r, float g, float b, float a) {
    uint32_t uR = static_cast<uint32_t>(std::clamp(r, 0.0f, 1.0f) * 255.0f);
    uint32_t uG = static_cast<uint32_t>(std::clamp(g, 0.0f, 1.0f) * 255.0f);
    uint32_t uB = static_cast<uint32_t>(std::clamp(b, 0.0f, 1.0f) * 255.0f);
    uint32_t uA = static_cast<uint32_t>(std::clamp(a, 0.0f, 1.0f) * 255.0f);

    uint32_t packedInt = (uA << 24) | (uB << 16) | (uG << 8) | uR;

    return static_cast<float>(packedInt) / 4294967295.0f; 
}

void unpackFloats(float packedFloat, float& r, float& g, float& b, float& a) {
    uint32_t packedInt = static_cast<uint32_t>(packedFloat * 4294967295.0f);

    r = ((packedInt >> 0)  & 0xFF) / 255.0f;
    g = ((packedInt >> 8)  & 0xFF) / 255.0f;
    b = ((packedInt >> 16) & 0xFF) / 255.0f;
    a = ((packedInt >> 24) & 0xFF) / 255.0f;
}