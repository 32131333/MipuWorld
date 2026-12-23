#pragma once

// Rml Image Entity

enum class RILoadedTextureType : uint8_t {
    Asset, Generated, Placeholder
};
struct RIEntity {
    RILoadedTextureType type;
    uintptr_t addr = 0;
};