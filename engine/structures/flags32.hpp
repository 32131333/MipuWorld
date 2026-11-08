#pragma once

#include <cstdint>
#include <bitset>
#include <string>
#include <sstream>
#include <bit>


struct Flags32 {
    uint32_t num = 0;

    void make(uint32_t n, bool active) {
        uint32_t f = 1 << (31-n);

        if (active) {
            num |= f;
        } else {
            num &= ~f;
        }
    }
    bool is(uint32_t n) {
        uint32_t f = 1 << (31-n);

        return (num & f) != 0;
    }

    float toFloat() const {
        // Для передачи куда-нибудь, например, в шейдер
        return std::bit_cast<float>(num);
    }



    std::string toString() const {
        std::stringstream ss;
        ss << std::bitset<32>(num);
        return ss.str();
    }
};