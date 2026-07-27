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

Изменено: проблема устранена
Т.к. весь код является один header с вписанными в нём реализациями
я прямо в Instance.hpp реализовал резолв и разрешил проблему с обратной зависимостью

*/


class Instance; // Опережающее объявление. Но тут достаточно знать, что объект будет существовать

struct InstancePointer {
    uint64_t InstanceID = 0;

    
    // Тест: повторение std::shared_ptr<...>
    // но без атомарных счётчиков
    // и с привязкой именно по айди
    // а не к сырому указателю

    // Важно также для скриптовой связки, т.к. элементы рискуют стать мусором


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
    // Неожиданно я узнал, что можно перегрузить оператор `->`
    // что могло бы мне сократить переход с Instance на InstancePointer в sol2-связке
    // Но уже пздно :P

    // Так что я им воспользуюсь, когда придёт время
    Instance* operator->() const {
        auto* i = resolve();
        if (!i) return std::runtime_error(std::string("InstancePointer: woah, you tried to get deleted or dont existed ever instance (")
            + std::to_string(InstanceID)
            + ")"
        );
        return i;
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