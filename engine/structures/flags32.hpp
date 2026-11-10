#pragma once

#include <cstdint>
#include <bitset>
#include <string>
#include <bit>


/*

Flag32
Он упаковывает до 32-флагов в одно значение.
Почему 32?
Потому что это int и float
А bool - это 1 бит
Чтобы не заполнять юниформы одним 1.0 и 0.0. Можно упаковать на битах флаги
Это устранит проблему того, что мне нужно тонны юниформ ради проверок

Есть также версия на 8бит. Единственное, что оно может решить - это то, что не придётся передавать bool одним байтом

*/


struct Flags32 {
    uint32_t num = 0U;

    void make(uint32_t n, bool active) noexcept {
        uint32_t f = 1U << (31-n);

        if (active) {
            num |= f;
        } else {
            num &= ~f;
        }
    }
    bool is(uint32_t n) noexcept {
        uint32_t f = 1U << (31-n);

        return (num & f) != 0;
    }

    float toFloat() const noexcept {
        // Для передачи куда-нибудь, например, в шейдер
        return std::bit_cast<float>(num);
    }



    std::string toString() const {
        return std::bitset<32>(num).to_string();
    }
};