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


class Instance; // Опережающее объявление. Функция объявлена после Instance в instance.hpp

struct InstancePointer {
    uint64_t InstanceID = 0;

    
    // Объявлен в Instance.hpp
    //static void whenNoOnePointAnymore(uint64_t id);

    /*InstancePointer() = default;

    void release() {
        if (InstanceID == 0) return;
        
        auto it = ref.find(InstanceID);
        if (it != ref.end()) {
            it->second--;
            if (it->second == 0) {
                ref.erase(it);
                whenNoOnePointAnymore(InstanceID);
            }
        }
        InstanceID = 0;
    }

    inline static std::unordered_map<uint64_t, uint16_t> ref;


    InstancePointer(uint64_t a) : InstanceID(a) {
        ref[InstanceID]++;
    }

    // ВАЖНО: Конструктор копирования (для корректной работы при копировании в C++/Sol2)
    InstancePointer(const InstancePointer& other) : InstanceID(other.InstanceID) {
        ref[InstanceID]++;
    }



    // Move-конструктор
    InstancePointer(InstancePointer&& other) noexcept : InstanceID(other.InstanceID) {
        // Обнуляем ID у other, чтобы его деструктор ничего не уменьшал
        other.InstanceID = 0; 
    }


    InstancePointer& operator=(const InstancePointer& other) {
        if (this != &other) {
            release();
            
            InstanceID = other.InstanceID;
            if (InstanceID != 0) {
                ref[InstanceID]++;
            }
        }
        return *this;
    }

    InstancePointer& operator=(InstancePointer&& other) noexcept {
        if (this != &other) {
            release();

            InstanceID = other.InstanceID;
            other.InstanceID = 0;
        }
        return *this;
    }

    ~InstancePointer() {
        release();
    }

    uint16_t getReferalCount() const {
        auto it = ref.find(InstanceID);
        if (it != ref.end()) {
            return it->second;
        }
        return 0;
    }*/





    // Обновлено
    // Раньше оно обращалось к главному элементу в родителе
    // и искало там то, что похоже на InstanceID
    // Но теперь оно ищет глобально
    Instance* resolve() const;

    /*
    КРИТИЧЕСКИ ОПАСНО: ВОЗМОЖНЫЙ Segmentation Fault
    Но код не используется, поэтому безопасно можно удалить,
    так как им практически никто не пользуетсяя

    void* resolved = nullptr;

    template <typename I>
    I* cached(I* self) {
        if (!resolved) return resolve<I>(self);
        return static_cast<I*>(resolved);
    }
    */

    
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
        return { 0 };
    }
};