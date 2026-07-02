#pragma once

#include <cstdint>
#include <algorithm>

float packFloats(float r, float g, float b, float a) {
    uint32_t uR = static_cast<uint32_t>(std::clamp(r,  0.0f, 1.0f) * 255.0f);
    uint32_t uG = static_cast<uint32_t>(std::clamp(g, 0.0f, 1.0f) * 255.0f);
    uint32_t uB = static_cast<uint32_t>(std::clamp(b,  0.0f, 1.0f) * 255.0f);
    uint32_t uA = static_cast<uint32_t>(std::clamp(a, 0.0f, 1.0f) * 255.0f);
    
    uint32_t packedInt = (uR << 24) | (uG << 16) | (uB << 8) | uA;
    
    if (packedInt == 0) packedInt = 1; 

    float packedFloat;
    std::memcpy(&packedFloat, &packedInt, sizeof(float));
    return packedFloat;
}