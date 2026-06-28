#pragma once

#include <cstdint>
#include <string>
#include <charconv>

//#include "Instance.hpp"

/*

АРХИТЕКТУРНАЯ ПРОБЛЕМА

Обратная зависимость
Эта структура должна использоваться в PropertyValue

Но PropertyValue сам зависим от Instance, и он должен инициализироваться первее :<

*/


struct InstancePointer {
    uint64_t InstanceID = 0;
    void* resolved = nullptr;

    template <typename I>
    I* resolve(I* self) {
        // Идём к главному родителю. Обычно это корневой класс, специально созданный для этой задачи
        // Прочем, даже если это и не так, функция вернёт самого себя
        I* parent = self->getRoot();
        
        I* result = parent->findInstanceByID(InstanceID);
        resolved = static_cast<void*>(result);
        return result;
    }

    template <typename I>
    I* cached(I* self) {
        if (!resolved) return resolve<I>(self);
        return static_cast<I*>(resolved);
    }

    
    std::string toString() const {
        return std::string("inst:") + std::to_string(InstanceID);
    }
    static InstancePointer fromString(const std::string& o) {
        // Отсекаем "inst:"
        std::string id_str = o.substr(5);
    
        uint64_t id = 0;
        std::from_chars(id_str.data(), id_str.data() + id_str.size(), id);

        return { id };
    }

    static InstancePointer zero() {
        return {0, nullptr};
    }
};