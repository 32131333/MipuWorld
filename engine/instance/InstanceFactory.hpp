#pragma once
#include "Instance.hpp"
#include <unordered_map>
#include <string>
#include <functional>
#include <iostream>

#include "../utils/IDGenerator.hpp"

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
    void registerClass(const std::string& className, CreatorFunc func) {
        creators[className] = func;
    }

    // Создание объекта по имени
    Instance* create(const std::string& className, bool generateId = true) {
        if (creators.find(className) != creators.end()) {
            Instance* r = creators[className]();
            if (generateId) {
                r->InstanceID = idgen.generate_id();
            }
            return r;
        }
        std::cout << "[System] There no Instance named as " << className << "! :<" << std::endl;
        return nullptr;
    }

private:
    std::unordered_map<std::string, CreatorFunc> creators;
};