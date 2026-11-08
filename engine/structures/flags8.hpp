#pragma once

#include <cstdint>
#include <bitset>
#include <string>
#include <sstream>

struct Flags8 {
    uint8_t num = 0;

    void make(uint8_t n, bool active) {
        uint8_t f = 1 << (7-n);

        if (active) {
            num |= f;
        } else {
            num &= ~f;
        }
    }
    bool is(uint8_t n) {
        uint8_t f = 1 << (7-n);

        return (num & f) != 0;
    }

    std::string toString() const {
        std::stringstream ss;
        ss << std::bitset<8>(num);
        return ss.str();
    }
};