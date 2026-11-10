#pragma once

#include <cstdint>
#include <bitset>
#include <string>

struct Flags8 {
    uint8_t num = 0U;

    void make(uint8_t n, bool active) noexcept {
        uint8_t f = 1U << (7-n);

        if (active) {
            num |= f;
        } else {
            num &= ~f;
        }
    }
    bool is(uint8_t n) noexcept {
        uint8_t f = 1U << (7-n);

        return (num & f) != 0;
    }

    std::string toString() const noexcept {
        return std::bitset<8>(num).to_string();
    }
};