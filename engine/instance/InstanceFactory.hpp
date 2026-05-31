#pragma once
#include "Instance.hpp"
#include <unordered_map>
#include <string>
#include <functional>
#include <iostream>

class InstanceFactory {
public:
    // Тип функции, которая создает экземпляр
    using CreatorFunc = std::function<Instance*()>;

    static InstanceFactory& getInstance() {
        static InstanceFactory instance;
        return instance;
    }

    // Регистрация класса
    void registerClass(const std::string& className, CreatorFunc func) {
        creators[className] = func;
    }

    // Создание объекта по имени
    Instance* create(const std::string& className) {
        if (creators.find(className) != creators.end()) {
            return creators[className]();
        }
        std::cout << "[System] There no Instance named as " << className << "!" << std::endl;
        return nullptr;
    }

private:
    std::unordered_map<std::string, CreatorFunc> creators;
};