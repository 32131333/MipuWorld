#pragma once
#include <unordered_map>
#include <string>
#include <functional>
#include <iostream>
#include <cstdint>


#include "Instance.hpp"
//#include "InstanceClasses.hpp" Обратная зависимость, невозможно использовать enum

//#include "magic_enum.hpp"

#include "../utils/IDGenerator.hpp"

enum class InstanceClassID : uint16_t;

class InstanceFactory {
public:
    // Тип функции, которая создает экземпляр
    using CreatorFunc = std::function<Instance*()>;

    static InstanceFactory& getInstance() {
        static InstanceFactory instance;
        return instance;
    }

    // Генератор id в зависимости от того, кто мы: клиент или сервер
    IDGenerator idgen{
#ifdef SERVER
        false
#else
        true
#endif
    }; 

    // Регистрация класса
    void registerClass(InstanceClassID classId, CreatorFunc func) {
        creators[classId] = func;
    }

    // Создание объекта по имени
    // Хотя InstanceClassID всё еще не готов, ему достаточно знать, что объект ваще существует
    Instance* create(InstanceClassID classId, uint64_t newId = 0) {
        if (creators.find(classId) != creators.end()) {
            Instance* r = creators[classId]();
            
            if (newId == 0) {
                r->InstanceID = idgen.generate_id();
            } else {
                r->InstanceID = newId;
            }

            // Из-за обратной зависимости я не могу пронести InstanceClassID в самый низ 
            r->InstanceClassID = (uint16_t)classId;
            r->born();
            return r;
        }
        return nullptr;
    }

    // Фолбэк + поддержка для сериализации в формате JSON
    // Реализовано в InstanceClasses.hpp, где уже заполнен перечисление айди инстансов
    Instance* create(const std::string& className, uint64_t newId = 0);
private:
    std::unordered_map<InstanceClassID, CreatorFunc> creators;
};