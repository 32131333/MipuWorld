#pragma once

#include <vector>

namespace TaskQueue {
    // Формирование параллельных задач по очередям
    // Если задача не выполнилась (функция вернула false, задача возвращается обратно в очередь)
    // А если всё-таки да, то задача снимается

    struct Task {
        bool(*tskAddr)(void*) = nullptr;
        void* argsPtr = nullptr;

        template<typename T>
        void writeArgs(T* args) {
            argsPtr = static_cast<void*>(args);
        }

        bool call() {
            return tskAddr(argsPtr);
        }
        // Т.к. передать много аргументов сложно, особенно с типами, пусть просто передают адрес из кучи, если оно нужно
    };

    std::vector<Task> queue;

    void tick() {
        auto it = queue.begin();
        while (it != queue.end()) {
            bool isSuccess = it->call();
            if (isSuccess) {
                it = queue.erase(it);
            } else {
                it++;
            }
        }
    }

    void make(Task task) {
        queue.push_back(std::move(task));
    }
};