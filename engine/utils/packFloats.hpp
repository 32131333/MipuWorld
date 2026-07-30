#pragma once

#include <cstdint>
#include <algorithm>

float packFloats(float r, float g, float b, float a) {
    uint32_t uR = static_cast<uint32_t>(std::clamp(r, 0.0f, 1.0f) * 255.0f);
    uint32_t uG = static_cast<uint32_t>(std::clamp(g, 0.0f, 1.0f) * 255.0f);
    uint32_t uB = static_cast<uint32_t>(std::clamp(b, 0.0f, 1.0f) * 255.0f);
    uint32_t uA = static_cast<uint32_t>(std::clamp(a, 0.0f, 1.0f) * 255.0f);
    
    // Порядок байт: R = bits 0..7, G = bits 8..15, B = bits 16..23, A = bits 24..31
    uint32_t packedInt = (uA << 24) | (uB << 16) | (uG << 8) | uR;

    float packedFloat;
    std::memcpy(&packedFloat, &packedInt, sizeof(float));
    return packedFloat;
}