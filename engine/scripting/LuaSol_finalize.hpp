#pragma once

#include "LuaSol.hpp"

#include <string>
#include <magic_enum.hpp>

#include "../structures/coords.hpp"
#include "../structures/color.hpp"


#define ENUM_REGISTER_LIST \
    X(PropertyID) \
    X(InstanceClassID)


sol::object ____InstanceGetProperty(sol::this_state ts, Instance& self, PropertyID id, bool lerping) {
    PropertyValue* val = self.getVariantProperty(id, lerping, false);
    if (!val) return sol::nil;

    StrictPropertyType type = self.PropertiesData[id].type;

    switch(type) {
        case StrictPropertyType::InstancePointer: {
            // Вот тут хз, но сам по себе низкоуровневый
            // Надо просто вернуть ссылку на сам инстанс
            InstancePointer& a = std::get<InstancePointer>(*val);

            Instance* r = a.cached<Instance>(&self);
            if (!r) return sol::nil;

            // Лучше возвращаем объект солу
            return sol::make_object(ts, r);
        }
        default:
            // Далее в основном все по стандарту
            return std::visit([ts](auto&& arg) -> sol::object {
                // Избавляемся от ошибки компиляции "arg == nullptr" для типов, которые не являются указателями
                using T = std::decay_t<decltype(arg)>;
                
                // Если тип — указатель, проверяем на nullptr
                if constexpr (std::is_pointer_v<T>) {
                    if (arg == nullptr) return sol::nil;
                    return sol::make_object(ts, arg);
                } 
                // Если это тип, который нельзя передавать в Lua
                else if constexpr (std::is_same_v<T, BinaryOrText>) {
                    return sol::nil; 
                }
                else {
                    return sol::make_object(ts, arg);
                }
            }, *val);
    }
}

namespace {
    void LuaSol_finalize_() {
        static bool ready = false;
        if (ready) return;
        ready = true;

        sol::state& state = RawLuaSolVM::get_shared_lua();

        //state["Enum"].get_or_create<sol::table>();

        // Регистрируем структуры

        state.new_usertype<Color4>(
            "Color4",
            sol::constructors<Color4(uint8_t, uint8_t, uint8_t), Color4(uint8_t, uint8_t, uint8_t, uint8_t), Color4()>(),

            "r", &Color4::r,
            "g", &Color4::g,
            "b", &Color4::b,
            "a", &Color4::a,

            sol::meta_function::to_string, &Color4::toHEXString,
            "toHEXString", &Color4::toHEXString
        );


        state.new_usertype<Vec3>(
            "Vec3",
            sol::constructors<Vec3(float, float, float), Vec3()>(),
            "x", &Vec3::x,
            "y", &Vec3::y,
            "z", &Vec3::z,
            "lerp", &Vec3::lerp,

            sol::meta_function::addition, &Vec3::operator+,
            sol::meta_function::subtraction, &Vec3::operator-,
            sol::meta_function::multiplication, &Vec3::operator*,
            sol::meta_function::equal_to, &Vec3::operator==,
            sol::meta_function::to_string, &Vec3::toString
        );

        state.new_usertype<Rotation>(
            "Rotation",
            sol::constructors<Rotation(float, float, float), Rotation()>(),
            "pitch", &Rotation::pitch,
            "yaw", &Rotation::yaw,
            "roll", &Rotation::roll,
            "lerp", &Rotation::lerp,

            sol::meta_function::to_string, &Rotation::toString
        );

        state.new_usertype<CFrame>(
            "CFrame",
            sol::constructors<
                CFrame(),
                CFrame(float, float, float),
                CFrame(float, float, float, float, float, float),
                CFrame(const Vec3&, const Rotation&),
                CFrame(const Vec3&)
            >(),
            "position", &CFrame::position,
            "rotation", &CFrame::rotation,
            "lerp", &CFrame::lerp,

        
            sol::meta_function::equal_to, &CFrame::operator==,
            sol::meta_function::to_string, &CFrame::toString,
        
            sol::meta_function::multiplication, sol::overload(
                sol::resolve<CFrame(const CFrame&) const>(&CFrame::operator*),
                sol::resolve<CFrame(const Vec3&) const>(&CFrame::operator*)
            )
        );



        // Самый базовый класс Instance
        state.new_usertype<Instance>(
            "Instance",
            sol::no_constructor,

            // Ownership
            "getOwner", &Instance::getOwner,
            "setNewOwner", [](Instance& self, Instance* who) {
                // На клиенте эта штука вообще, не стоило бы ей работать, но ладно
                self.setNewOwner(who);
            },

            "isA", &Instance::isA,
            "isAncestorOf", &Instance::isAncestorOf,
            "isDescendantOf", &Instance::isDescendantOf,
            "findFisrtChild", &Instance::findFisrtChild,
            "findFirstChildWhichIsA", &Instance::findFirstChildWhichIsA,
            "findInstanceByID", &Instance::findInstanceByID,
            "getParentUntilIsA", &Instance::getParentUntilIsA,
            "getRoot", &Instance::getRoot,
            "appendChild", [](Instance& self, Instance* i) { self.appendChild(*i, true); },
            "removeChild", [](Instance& self, Instance* i) { self.removeChild(*i, true); },

            "propertyExists", [](Instance& self, PropertyID id) { return self.propertyExists(id); },
            "setProperty", [](Instance& self, PropertyID key, PropertyValue value, bool lerping) {
                return self.setProperty(
                    key,
                    value,
                    true, // Реплицируется
                    lerping, // Интерполируемое
                    "scripted" // Причина изменения свойства
                );
            },
            "getProperty", [](sol::this_state ts, Instance& self, PropertyID key/*, bool lerping*/) {
                return ____InstanceGetProperty(ts, self, key, false);
            },

            // Индексы
            // Просто оставим параллельно со свойствами

            // Перехват ЧТЕНИЯ: instance.Age или instance["Age"]
            // Функция должна принимать (self, key) и возвращать значение (или sol::object)
            sol::meta_function::index, [](sol::this_state ts, Instance& self, PropertyID key) {
                // Вызываем вашу функцию чтения (lerping = false по умолчанию для индекса)
                return ____InstanceGetProperty(ts, self, key, false);
            },
            // Перехват ЗАПИСИ: instance.Age = 10 или instance["Age"] = 10
            // Функция должна принимать (self, key, value)
            sol::meta_function::new_index, [](Instance& self, PropertyID key, PropertyValue value) {
                self.setProperty(key, value, true, false, "scripted");
            },

            // Как я узнал, sol автоматически работает с std::vector
            "getDescendants", &Instance::getDescendants,
            "getChildren", &Instance::getChildren
        );
        /* 
        Надо проверить:
        - std::vector<Instance*> getDescendants <- как с ним. 
        - Все операции со свойствами. Аргумент может быть так строковым(благодаря magic_enum), так и номерным
        - Значение свойства (PropertyValue) являтеся std::variant
        - Сигналы. Скорее, надо писать тяжелую абстракцию для них, т.к. в отличии от нативного кода, Lua-скрипты могут быть отключены
        */
    }

    template <typename E>
    void registerEnum(sol::state& state, const std::string& name) {
        auto table = state["Enum"].get_or_create<sol::table>();

        auto entr = magic_enum::enum_entries<E>();

        sol::table a = state.create_table();

        sol::table enum_table = state.create_table();
        for (const auto& [value, name] : entr) {
            a[name.data()] = value;
        }

        table[name] = a;
    }

    // что делает constexpr? Ну, вроде бы сохраняет значения прямо во время компиляции кода и записывает результат в коде? Врядли
    // Что означает ошибка " error: cannot bind non-const lvalue reference of type 'sol::table&' {aka 'sol::basic_table_core<false, sol::basic_reference<false> >&'} to an rvalue of type 'sol::table' {aka 'sol::basic_table_core<false, sol::basic_reference<false> >'}" ?

    // Короче для этой штуковины нужны особые правила компиляцции
    // иначе сломается линковка
}

inline void LuaSol_finalize() {
    LuaSol_finalize_();

    sol::state& state = RawLuaSolVM::get_shared_lua();

    // Крч макросы конечно устаревщая вещь, но без них не особо далеко уйду
    // Для более сложных классов, например, из класса Instance,
    // скорее всего, мне придется вручную генерировать код

    // Правда, через что генерировать код?
    // Может изучить рефлексии?
    // Или написать скрипт, например, на Python, для этого?
    // Я не знаю

    // Да, я только все ещё пытаюсь понять C++

#define X(name) registerEnum<name>(state, #name);
    ENUM_REGISTER_LIST
#undef X
    // #name должна превращаться в "строку"
}