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
    Instance* create(InstanceClassID classId, bool generateId = true) {
        if (creators.find(classId) != creators.end()) {
            Instance* r = creators[classId]();
            if (generateId) {
                r->InstanceID = idgen.generate_id();
            }

            // Из-за обратной зависимости я не могу пронести InstanceClassID в самый низ 
            r->InstanceClassID = (uint16_t)classId;
            return r;
        }
        return nullptr;
    }

    // Фолбэк. А также поддержка для сериализации в формате JSON
    /*Instance* create(const std::string& className, bool generateId = true) {
        auto cls = magic_enum::enum_cast<InstanceClassID>(className);
        if (cls.has_value()) {
            return create(cls.value(), generateId);
        } else {
            std::cout << "[System] There no Instance named as " << className << "! :<" << std::endl;
        }
    }*/
    Instance* create(const std::string& className, bool generateId = true);
private:
    std::unordered_map<InstanceClassID, CreatorFunc> creators;
};