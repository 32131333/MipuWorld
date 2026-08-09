#pragma once
#include <any>
#include <stdexcept>

struct any_caster {
    template<typename T>
    static T cast(const std::any& a) {
        if (a.type() != typeid(T)) {
            throw std::bad_any_cast();
        }
        return std::any_cast<T>(a);
    }
};