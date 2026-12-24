#pragma once

#include "LuaSol.hpp"

#include <string>
#include <magic_enum.hpp>
#include <variant>

#include "../structures/coords.hpp"
#include "../structures/color.hpp"


#define ENUM_REGISTER_LIST \
    X(PropertyID) \
    X(InstanceClassID) \
    X(PlayerCameraMode) \
    X(InstanceMoveType) \
    X(KeyCode) \
    X(Shape) \
    X(CollisionShapeType)

#define SOL_REGISTERED_USERDATAS \
    X(CFrame) \
    X(Color4) \
    X(Vec3) \
    X(Rotation) \
    X(InstancePointer) \
    X(PartTouchedInfo)

sol::object ____InstanceGetProperty(sol::this_state ts, Instance* self, PropertyID id, bool dontlerping = false) {
    const auto& data = self->getPropertyData(id);
    
    // getProperty(data, lerping) возвращает адресную ссылку на объект
    if (data.type == StrictPropertyType::Float) return sol::make_object(ts, *self->getProperty<float>(data, dontlerping));
    else if (data.type == StrictPropertyType::Double) return sol::make_object(ts, *self->getProperty<double>(data, dontlerping));
    else if (data.type == StrictPropertyType::Integer) return sol::make_object(ts, *self->getProperty<int>(data, dontlerping));
    else if (data.type == StrictPropertyType::UnsignedInteger) return sol::make_object(ts, *self->getProperty<unsigned int>(data, dontlerping));
    else if (data.type == StrictPropertyType::Integer8) return sol::make_object(ts, *self->getProperty<int8_t>(data, dontlerping));
    else if (data.type == StrictPropertyType::UnsignedInteger8) return sol::make_object(ts, *self->getProperty<uint8_t>(data, dontlerping));
    else if (data.type == StrictPropertyType::Integer16) return sol::make_object(ts, *self->getProperty<int16_t>(data, dontlerping));
    else if (data.type == StrictPropertyType::UnsignedInteger16) return sol::make_object(ts, *self->getProperty<uint16_t>(data, dontlerping));
    else if (data.type == StrictPropertyType::Integer64) return sol::make_object(ts, *self->getProperty<int64_t>(data, dontlerping));
    else if (data.type == StrictPropertyType::UnsignedInteger64) return sol::make_object(ts, *self->getProperty<uint64_t>(data, dontlerping));
    else if (data.type == StrictPropertyType::Bool) return sol::make_object(ts, *self->getProperty<bool>(data, dontlerping));
    else if (data.type == StrictPropertyType::String) return sol::make_object(ts, *self->getProperty<std::string>(data, dontlerping));
    else if (data.type == StrictPropertyType::Vector3) return sol::make_object(ts, *self->getProperty<Vec3>(data, dontlerping));
    else if (data.type == StrictPropertyType::Color) return sol::make_object(ts, *self->getProperty<Color4>(data, dontlerping));
    else if (data.type == StrictPropertyType::CFrame) return sol::make_object(ts, *self->getProperty<CFrame>(data, dontlerping));
    else if (data.type == StrictPropertyType::InstancePointer) return sol::make_object(ts, *self->getProperty<InstancePointer>(data, dontlerping));
    else return sol::nil;
}

void ____InstanceSetProperty(Instance* self, PropertyID key, sol::object val, bool l) {
    const auto& data = self->getPropertyData(key);

    #define d(TYPE, Type) \
        if (data.type == StrictPropertyType::TYPE) return self->setProperty<Type>(key, val.as<Type>(), true, l, "scripted");
    
    #define rd(TYPE, Type0, Type1) \
        if (data.type == StrictPropertyType::TYPE) return self->setProperty<Type0>(key, static_cast<Type0>(val.as<Type1>()), true, l, "scripted");

    rd(Float, float, double)
    else rd(Double, double, double)
    else rd(Integer, int, double)
    else rd(UnsignedInteger, unsigned int, double)
    else rd(Integer8, int8_t, double)
    else rd(UnsignedInteger8, uint8_t, double)
    else rd(Integer16, int16_t, double)
    else rd(UnsignedInteger16, uint16_t, double)
    else rd(Integer64, int64_t, double)
    else rd(UnsignedInteger64, uint64_t, double)
    else d(Bool, bool)
    else d(String, std::string)
    else d(Vector3, Vec3)
    else d(Color, Color4)
    else d(CFrame, CFrame)
    else d(InstancePointer, InstancePointer)

    #undef d
    #undef rd
}

template <typename Variant, typename First, typename... Rest>
Variant any_to_variant_impl(const std::any& a) {
    if (a.type() == typeid(First)) {
        return std::any_cast<First>(a);
    }
    if constexpr (sizeof...(Rest) > 0) {
        return any_to_variant_impl<Variant, Rest...>(a);
    }
    throw std::runtime_error("Unsupported type in std::any");
}


// PropertyValue не может передать все значения, поэтому мне нужно объявить полный набор используемых значений в скриптовой части
using _ScriptingUsingTypes = std::variant<
    std::string, int, float,
    double, uint8_t, int8_t, uint16_t, int16_t,
    uint64_t, int64_t,
#define X(name) name, 
    SOL_REGISTERED_USERDATAS
#undef X
    bool, std::nullptr_t,
    
    sol::as_table_t<std::vector<InstancePointer>>
>;

template<typename VariantType>
VariantType any_to_variant(const std::any& a) {
    if (!a.has_value()) {
        return {};
    }

    if (a.type() == typeid(std::string)) {
        return std::any_cast<std::string>(a);
    }
    // C-стайл строки практически не используются
    // сомневаюсь, что их будут использовать
    // но если сущестуют, я лучше их передам, как строки из C++
    if (a.type() == typeid(const char*)) {
        const char* cstr = std::any_cast<const char*>(a);
        return cstr ? std::string(cstr) : std::string();
    }

    // Если передан какой-нибудь неожиданный инстанс
    if (a.type() == typeid(Instance*)) {
        Instance* i = std::any_cast<Instance*>(a);
        return InstancePointer{ i->InstanceID };
    }

    if (a.type() == typeid(int)) {
        return static_cast<int>(std::any_cast<int>(a));
    }
    if (a.type() == typeid(float)) {
        return static_cast<float>(std::any_cast<float>(a));
    }
    if (a.type() == typeid(bool)) {
        return std::any_cast<bool>(a);
    }

    if (a.type() == typeid(double)) {
        return static_cast<double>(std::any_cast<double>(a));
    }

    // Стандартированные беззнаковые целые, которые используются в приложении
    // конечно в вариантах их не используют, но а вдруг

    if (a.type() == typeid(uint64_t)) {
        return static_cast<uint64_t>(std::any_cast<uint64_t>(a));
    }
    if (a.type() == typeid(int64_t)) {
        return static_cast<int64_t>(std::any_cast<int64_t>(a));
    }
    if (a.type() == typeid(uint8_t)) {
        return static_cast<uint8_t>(std::any_cast<uint8_t>(a));
    }
    if (a.type() == typeid(int8_t)) {
        return static_cast<int8_t>(std::any_cast<int8_t>(a));
    }
    if (a.type() == typeid(uint16_t)) {
        return static_cast<uint16_t>(std::any_cast<uint16_t>(a));
    }
    if (a.type() == typeid(int16_t)) {
        return static_cast<int16_t>(std::any_cast<int16_t>(a));
    }

    // Я не знаю, нормально это, или нет
    // Вроде чистого std::vector нету
    // Скриптовая часть не понимает, что такое Instance*
    if (const auto* data = std::any_cast<std::vector<Instance*>>(&a)) {
        std::vector<InstancePointer> result;
        result.reserve(data->size());

        for (const Instance* inst : *data) {
            if (inst) {
                result.push_back({ inst->InstanceID });
            }
        }

        return sol::as_table(std::move(result));
    }

    // Перечисления, которые ивправду зарегистрированы
#define X(name) if (a.type() == typeid(name)) return static_cast<int>(std::any_cast<name>(a));
    ENUM_REGISTER_LIST
#undef X
#define X(name) if (a.type() == typeid(name)) return std::any_cast<name>(a);
    SOL_REGISTERED_USERDATAS
#undef X

    throw std::runtime_error(std::string("Unsupported type in std::any: ") + a.type().name());
}

class ConnectionAbstraction {
private:
    SignalConnection connect;
public:
    ConnectionAbstraction(SignalConnection c) : connect(std::move(connect)) {}
    void disconnect() {
        connect.disconnect();
    }
    ~ConnectionAbstraction() {
        // Предположение: когда объект полностью забывается из стека sol::enviroment
        // выполняется декструктор
        // Так как сама по себе функцция может стать повреждённой после закрытия стека
        // сложно гарантировать, что ничто не приведёт к крашу или непредвиденным поведениям
        // Но эта абстракция как раз и должна дополнять сам нативный коннект: он будет самоотключаться
        // в случае гибели стека

        // Однако могу ли я гарантировать, что SignalConnection может не уничтожиться?
        // Стоит когда-нибудь проверить ради безопасности
        disconnect();
    }

    ConnectionAbstraction(const ConnectionAbstraction&) = delete;
    ConnectionAbstraction& operator=(const ConnectionAbstraction&) = delete;
    ConnectionAbstraction(ConnectionAbstraction&&) = default;
    ConnectionAbstraction& operator=(ConnectionAbstraction&&) = default;
};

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
            sol::constructors<
                Color4(uint8_t, uint8_t, uint8_t),
                Color4(uint8_t, uint8_t, uint8_t, uint8_t),
                Color4()
            >(),

            "fromBytes", &Color4::fromBytes,

            "r", &Color4::r,
            "g", &Color4::g,
            "b", &Color4::b,
            "a", &Color4::a,

            sol::meta_function::addition, &Color4::operator+,
            sol::meta_function::subtraction, &Color4::operator-,
            sol::meta_function::multiplication, &Color4::operator*,
            sol::meta_function::equal_to, &Color4::operator==,
            "toHEXString", &Color4::toHEXString,
            "toFloatTypeString", &Color4::toFloatTypeString,

            sol::meta_function::to_string, [](const Color4& self) -> std::string {
                if (self.fromBytes) {
                    return "Color from web/hex/bytes (" + self.toHEXString() + ")";
                }
                return "A float-type color (" + self.toFloatTypeString() + ")";
            },


            "fromHEXString", &Color4::fromHEXString,
            "fromFloats", &Color4::fromFloats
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
            sol::constructors<
                Rotation(float, float, float, float),
                Rotation(float, float, float),
                Rotation()
            >(),
            "x", &Rotation::x,
            "y", &Rotation::y,
            "z", &Rotation::z,
            "w", &Rotation::w,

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



        // Вспомогательные структуры, их необязательно регистрировать
        // Ток стоит не забывать добавить их в SOL_REGISTERED_USERDATAS
        // для передачи в скриптах
        state.new_usertype<PartTouchedInfo>(
            "PartTouchedInfo",
            sol::no_constructor,

            "in1", &PartTouchedInfo::in1,
            "in2", &PartTouchedInfo::in2,
            "worldSpaceNormal", &PartTouchedInfo::worldSpaceNormal,
            "penetrationDepth", &PartTouchedInfo::penetrationDepth
        );




        // Самый базовый класс Instance
        /*state.new_usertype<Instance>(
            "Instance",
            sol::no_constructor,

            "InstanceID", &Instance::InstanceID,

            // Ownership
            "getOwner", &Instance::getOwner,
            "setNewOwner", [](Instance& self, Instance* who) {
                // На клиенте эта штука вообще, не стоило бы ей работать, но ладно
                self.setNewOwner(who);
            },

            "parent", &Instance::Parent,

            "isA", &Instance::isA,
            "isAncestorOf", &Instance::isAncestorOf,
            "isDescendantOf", &Instance::isDescendantOf,
            "findFisrtChild", &Instance::findFisrtChild,
            "findFirstChildWhichIsA", &Instance::findFirstChildWhichIsA,
            "findInstanceByID", &Instance::findInstanceByID,
            "getParentUntilIsA", &Instance::getParentUntilIsA,
            "getRoot", &Instance::getRoot,

            "appendChild", [](Instance& self, Instance* i) { self.appendChild(i, true); },
            "removeChild", [](Instance& self, Instance* i) { self.removeChild(i, true); },

            "propertyExists", [](Instance& self, PropertyID id) { return self.propertyExists(id); },
            "setProperty", [](Instance& self, PropertyID key, sol::object value, std::optional<bool> lerping) {
                PropertyValue val = value.as<PropertyValue>();
                StrictPropertyType type = self.PropertiesData[key].type;

                // int и float
                if (type == StrictPropertyType::Integer) {
                    auto d = value.as<double>();
                    val = static_cast<int>(d);
                }
                if (type == StrictPropertyType::Float) {
                    auto d = value.as<double>();
                    val = static_cast<float>(d);
                }

                return self.setProperty(
                    key,
                    val,
                    true, // Реплицируется
                    lerping.value_or(true), // Интерполируемое
                    "scripted" // Причина изменения свойства
                );
            },
            "getProperty", [](sol::this_state ts, Instance& self, PropertyID key) {
                return ____InstanceGetProperty(ts, self, key, false);
            },

            // Индексы
            // Просто оставим параллельно со свойствами
            sol::meta_function::index, [](sol::this_state ts, Instance& self, sol::object obj) -> sol::object {
                if (obj.is<std::string>()) {
                    std::string name = obj.as<std::string>();

                    Instance* firstChild = self.findFisrtChild(name);
                    if (!firstChild) return sol::nil;
                    return sol::make_object(ts, firstChild);
                }
                
                PropertyID key = obj.as<PropertyID>(); // Вроде его можно обратить в Enum
                if (self.propertyExists(key)) { 
                    // Свойства не существует
                    // можно скипать
                    return ____InstanceGetProperty(ts, self, key, false);
                }

                return sol::nil;
            },
            sol::meta_function::new_index, [](Instance& self, PropertyID key, sol::object value) {
                PropertyValue val = value.as<PropertyValue>();
                StrictPropertyType type = self.PropertiesData[key].type;

                // int и float
                if (type == StrictPropertyType::Integer) {
                    auto d = value.as<double>();
                    val = static_cast<int>(d);
                }
                if (type == StrictPropertyType::Float) {
                    auto d = value.as<double>();
                    val = static_cast<float>(d);
                }

                self.setProperty(key, val, true, false, "scripted");
            },

            // Как я узнал, sol автоматически работает с std::vector
            "getDescendants", &Instance::getDescendants,
            "getChildren", &Instance::getChildren,


            "whoami", [](sol::this_state th, Instance& self) -> sol::object {
                auto* si = self.whoami();
                if (!si) return sol::nil;
                if (si->PlayerID == 0) return sol::nil;

                return sol::make_object(th, si->PlayerID); 
            },

            "destroy", [](Instance& self) {
                // Проблема:
                // Я не знаю, если вызвать `delete self`, то что произойдёт?
                // В последний раз вызов этой фнукции гарантированно приводило к крашу приложения
                if (self.destroyable) return self.destroy(false);
                // Аргумент false отключает удаление объекта из памяти
            }
        );
        */


        state.new_usertype<ConnectionAbstraction>(
            "Connection",
            sol::no_constructor,

            "disconnect", [](sol::this_environment te, sol::object a) {
                ConnectionAbstraction& self = a.as<ConnectionAbstraction>();
                self.disconnect();
                
                if (te) {
                    sol::environment env = te;
                    auto tble_opt = env["_connections"].get<sol::optional<sol::table>>();
                    if (tble_opt) {
                        (*tble_opt)[a] = sol::lua_nil;
                    }
                }
            }
        );
        state.new_usertype<SoRawSignal>(
            "Signal",
            sol::no_constructor,

            "connect", [](sol::this_environment te, SoRawSignal& this_signal, sol::protected_function func) -> sol::object {
                if (!te) return sol::nil;

                auto c = this_signal.connect_any([f = std::move(func)](const std::vector<std::any>& args) mutable {
                    // Заворачиваем ВСЁ внутрь try, чтобы ни одно исключение C++ не утекло в стек
                    try {
                        std::vector<_ScriptingUsingTypes> vals;
                        vals.reserve(args.size());

                        for (const auto& a : args) {
                            vals.push_back(any_to_variant<_ScriptingUsingTypes>(a));
                        }

                        sol::protected_function_result r = f(sol::as_args(vals));

                        if (!r.valid()) {
                            sol::error err = r;
                            std::cerr << "[ScriptingLog/Signal/Err] Lua error during event: " << err.what() << std::endl;
                        }
                    } 
                    catch (const std::bad_any_cast& err) {
                        std::cerr << "[ScriptingLog/Signal/Err] Mismatch in signal argument types (bad_any_cast): " << err.what() << std::endl;
                    } 
                    catch (const std::exception& err) {
                        std::cerr << "[ScriptingLog/Err] Critical error during handling event: " << err.what() << std::endl;
                    }
                });

                sol::environment env = te;
                auto tble = env["_connections"].get_or_create<sol::table>();
                sol::object ca = sol::make_object(env.lua_state(), ConnectionAbstraction(c));

                tble[ca] = true;
                return ca;
            }
        );


        // Тест. Заместо сырого адреса будет InstancePointer
        // Изначально он создавался для свойств
        // Но по-моему он неожиданно стал подходящим и для другой задачи
        state.new_usertype<InstancePointer>(
            "Instance",
            sol::no_constructor,

            "InstanceID", sol::property([](InstancePointer& self) {
                return self.InstanceID;
            }),
            "_isExists", [](InstancePointer& self) {
                Instance* i = self.resolve();

                // nullptr означает нулевой указатель, который относится к 0x0.
                // Довольно забавно
                // Я просто привык, что в программировании чаще всего это null, обозначающий пустоту
                // а здесь то, что буквально нулевой адрес

                return i != nullptr;
            },

            
            // Ownership
            "getOwner", [](sol::this_state ts, InstancePointer& self) -> sol::object { 
                Instance* i = self.resolve();
                if (!i) return sol::nil;

                Instance* own = i->getOwner();
                if (!own) return sol::nil;

                return sol::make_object(ts, InstancePointer{ own->InstanceID });
            },
            "setNewOwner", [](InstancePointer& self, InstancePointer* who) {
                // На клиенте эта штука вообще, не стоило бы ей работать, но ладно
                Instance* i = self.resolve();
                if (!i) return;

                if (!who) i->setNewOwner(nullptr);
                else { 
                    Instance* ni = who->resolve();
                    i->setNewOwner(ni);
                }
            },

            "parent", sol::property(
                [](InstancePointer& self) -> std::optional<InstancePointer> {
                    Instance* i = self.resolve();
                    if (!i || !i->Parent) {
                        return std::nullopt;
                    }
                    return InstancePointer{ i->Parent->InstanceID };
                },
                [](InstancePointer& self, sol::object who) {
                    Instance* i = self.resolve();
                    if (!i) return;

                    if (who.is<InstancePointer>()) {
                        auto& newParent = who.as<InstancePointer>();
                        Instance* ni = newParent.resolve();
                        if (ni) {
                            ni->appendChild(i);
                        } else if (i->Parent) {
                            i->Parent->removeChild(i);
                        }
                    } else {
                        if (i->Parent) {
                            i->Parent->removeChild(i);
                        }
                    }
                }
            ),

            "isA", [](InstancePointer& self, const std::string& a) {
                auto* i = self.resolve();
                if (!i) return false;

                return i->isA(a);
            },
            "isAncestorOf", [](InstancePointer& self, InstancePointer& a) {
                auto* i = self.resolve();
                auto* ai = a.resolve();
                if (!i || !ai) return false;

                return i->isAncestorOf(ai);
            },
            "isDescendantOf", [](InstancePointer& self, InstancePointer& a) {
                auto* i = self.resolve();
                auto* ai = a.resolve();
                if (!i || !ai) return false;

                return i->isDescendantOf(ai);
            },
            "findFisrtChild", [](sol::this_state ts, InstancePointer& self, const std::string& a) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                Instance* finded = i->findFisrtChild(a);
                if (!finded) return sol::nil;
                else return sol::make_object(ts, InstancePointer{ finded->InstanceID });
            },
            "findFirstChildWhichIsA", [](sol::this_state ts, InstancePointer& self, const std::string& a) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                Instance* finded = i->findFirstChildWhichIsA(a);
                if (!finded) return sol::nil;
                else return sol::make_object(ts, InstancePointer{ finded->InstanceID });
            },
            "getParentUntilIsA", [](sol::this_state ts, InstancePointer& self, const std::string& a) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                Instance* finded = i->getParentUntilIsA(a);
                if (!finded) return sol::nil;
                else return sol::make_object(ts, InstancePointer{ finded->InstanceID });
            },
            "findInstanceByID", [](sol::this_state ts, InstancePointer& self, uint64_t a) -> sol::object {
                // Тут практически уже всё независимо от принадлежности к объекту
                Instance* i = Instance::findInstanceByID(a);
                if (i) return sol::make_object(ts, InstancePointer{ a });
                return sol::nil;
            },
            "getRoot", [](sol::this_state ts, InstancePointer& self) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                Instance* a = i->getRoot();
                // Тут Функция гарантированно возвращает инстанс
                return sol::make_object(ts, InstancePointer{ a->InstanceID });
            },

            "appendChild", [](InstancePointer& self, InstancePointer& who) {
                auto* i = self.resolve();
                if (!i) return;

                Instance* ni = who.resolve();
                if (ni) {
                    i->appendChild(ni);
                }
            },
            "removeChild", [](InstancePointer& self, InstancePointer& who) {
                auto* i = self.resolve();
                if (!i) return;

                Instance* ni = who.resolve();
                if (ni) {
                    ni->removeChild(i);
                }
            },

            /*"propertyExists", [](InstancePointer& self, PropertyID id) { 
                auto* i = self.resolve();
                if (!i) return false;

                return i->propertyExists(id);
            },*/
            "setProperty", [](InstancePointer& self, PropertyID key, sol::object value, std::optional<bool> lerping) {
                auto* i = self.resolve();
                if (!i) return;

                ____InstanceSetProperty(i, key, value, lerping.value_or(true));
            },
            "getProperty", [](sol::this_state ts, InstancePointer& self, PropertyID key, bool dontlerping = false) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                return ____InstanceGetProperty(ts, i, key, dontlerping); // Вовзращает sol::object
            },

            // Как я узнал, sol автоматически работает с std::vector
            "getDescendants", [](sol::this_state ts, InstancePointer& self) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                const auto& b = i->getDescendants();
                
                std::vector<InstancePointer> r;
                r.reserve(b.size()); // Занимает необходимую память
                for (auto ptr : b) r.push_back(InstancePointer{ ptr->InstanceID });

                return sol::make_object(ts, r);
            },
            "getChildren", [](sol::this_state ts, InstancePointer& self) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                const auto& b = i->getChildren();

                std::vector<InstancePointer> r;
                r.reserve(b.size()); // Занимает необходимую память
                for (auto ptr : b) r.push_back(InstancePointer{ ptr->InstanceID });

                return sol::make_object(ts, r);
            },


            "whoami", [](sol::this_state th, InstancePointer& self) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                auto* si = i->whoami();
                if (!si) return sol::nil;
                if (si->PlayerID == 0) return sol::nil;

                // si->PlayerID является айди одержимого инстанса самим игроком
                return sol::make_object(th, InstancePointer{ si->PlayerID });
            },

            "destroy", [](InstancePointer& self) {
                auto* i = self.resolve();
                if (!i) return;
                
                if (i->destroyable) i->destroy();
            },

            sol::meta_function::to_string, [](sol::this_state ts, InstancePointer& self) -> sol::object {
                return sol::make_object(ts, std::string("Instance ")+std::to_string(self.InstanceID));
            },


            // Индексы
            sol::meta_function::index, [](sol::this_state ts, InstancePointer& self, sol::object obj) -> sol::object {
                auto* i = self.resolve();
                if (!i) return sol::nil;

                if (obj.is<std::string>()) {
                    std::string name = obj.as<std::string>();

                    // Сигналы
                    const auto& signals = i->getSignalRegistry();
                    auto sit = signals.find(name);
                    if (sit != signals.end()) {
                        return sol::make_object(ts, sit->second);
                    }

                    // Методы
                    const auto& methods = i->getTypeErasedFunctions();
                    auto mit = methods.find(name);
                    if (mit != methods.end()) {
                        // Как вернуть метод?
                        return sol::make_object(ts, [i, name](sol::variadic_args va) {
                            std::vector<std::any> args;
                            args.reserve(va.size());

                            for (const auto& arg : va) {
                                // Хорошо, я посмотрел в гитхабе
                                // видимо самый простой способ
                                // это превратить в std::variant
                                // Которую библиотека очень нативно понимает
                                // для методов класса я применяю стирание типов (std::any)
                                args.push_back(
                                    std::visit([](auto&& val) -> std::any {
                                        return std::forward<decltype(val)>(val); 
                                    }, arg.as<_ScriptingUsingTypes>())
                                ); 
                            }

                            return any_to_variant<_ScriptingUsingTypes>(i->callAny(name, args)); 
                        });
                    }


                    // Если свойство, написанное строкой
                    auto eid = magic_enum::enum_cast<PropertyID>(name);
                    if (eid.has_value()) {
                        return ____InstanceGetProperty(ts, i, eid.value(), true);
                    }


                    // Первый ребёнок
                    Instance* firstChild = i->findFisrtChild(name);
                    if (firstChild) return sol::make_object(ts, InstancePointer{ firstChild->InstanceID });


                    return sol::nil;
                }
                
                PropertyID key = obj.as<PropertyID>(); // Вроде его можно обратить в Enum
                
                return ____InstanceGetProperty(ts, i, key, true);

                return sol::nil;
            },
            sol::meta_function::new_index, [](InstancePointer& self, sol::object key, sol::object value) {
                auto* i = self.resolve();
                if (!i) return;

                if (key.is<PropertyID>()) {
                    auto _key = key.as<PropertyID>();
                    ____InstanceSetProperty(i, _key, value, false);
                } else if (key.is<std::string>()) {
                    auto name = key.as<std::string>();
                    // Если свойство, написанное строкой
                    auto eid = magic_enum::enum_cast<PropertyID>(name);
                    if (eid.has_value()) {
                        ____InstanceSetProperty(i, eid.value(), value, false);
                    } else {
                        throw std::runtime_error("Undefined property (only properties supported)");
                    }
                } else {
                    throw std::runtime_error("Undefined type (only properties supported)");
                }
            }
        );

        state["Instance"]["new"] = [](sol::this_state st, sol::object obj) -> sol::object {
            // Вовзращается ссылка на инстанс
            // Вообще, как-то следовало бы показать, что он может использоваться
            // , и не использоваться

            InstanceClassID idd;

            if (obj.is<std::string>()) {
                auto a = obj.as<std::string>();
                auto i = magic_enum::enum_cast<InstanceClassID>(a);
                if (i.has_value()) {
                    idd = i.value();
                } else {
                    throw std::runtime_error("Unknown instance type");
                }
            } else if (obj.is<InstanceClassID>()) {
                idd = obj.as<InstanceClassID>();
            } else {
                throw std::runtime_error("Incorrect type: Use string or Enum.InstanceClassID");
            }


            Instance* child = InstanceFactory::getInstance().create(idd);


            if (!child) return sol::nil; // По какой-либо причине объект не создался
#if defined(CLIENT)
            child->local = true;
#endif

            // Обновление: тестовый переход заместо инстансов на его промежуточный: InstancePointer
            // или указатель инстанса
            // Вообще, структура раньше являлся важным только для свойств, но, похоже, оно может выполнять роль
            // и здесь
            return sol::make_object(st, InstancePointer{ child->InstanceID });
        };

        state["Instance"]["fromInstanceID"] = [](sol::this_state st, uint64_t iid) -> sol::object {
            return sol::make_object(st, InstancePointer{ iid });
        };
        /* 
        Надо проверить:
        - std::vector<Instance*> getDescendants <- как с ним. 
        - Все операции со свойствами. Аргумент может быть так строковым(благодаря magic_enum), так и номерным
        - Значение свойства (PropertyValue) являтеся std::variant
        - Сигналы. Скорее, надо писать тяжелую абстракцию для них, т.к. в отличии от нативного кода, Lua-скрипты могут быть отключены

        ПРОБЛЕМА!
        Фабрика инстансов в скриптах работает крайне нестабильно
        Однако мне ещё не удалось проверить, на каком этапе
        Хотя погоди, что насчет appendChild? То, что я довольно давно не трогал
        */
    }

    /*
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
    }*/
    /*template <typename E>
    void registerEnum(sol::state& state, const std::string& name) {
        auto table = state["Enum"].get_or_create<sol::table>();

        constexpr auto entries = magic_enum::enum_entries<E>();

        std::vector<std::pair<std::string_view, E>> items;
        items.reserve(entries.size());
    
        for (const auto& [value, enum_name] : entries) {
            items.emplace_back(enum_name, value);
        }

        table.new_enum<E, true>(name, items);
    }*/


    template <typename E, std::size_t... I>
    void register_enum_impl(sol::table& table, std::string_view name, std::index_sequence<I...>) {
        constexpr auto entries = magic_enum::enum_entries<E>();
        
        // Распаковываем пары в плоский список аргументов: name, key0, val0, key1, val1, ...
        std::apply([&](auto&&... args) {
            table.new_enum<true>(name, std::forward<decltype(args)>(args)...);
        }, std::tuple_cat(std::make_tuple(entries[I].second, entries[I].first)...));
    }

    template <typename E>
    void registerEnum(sol::state& state, const std::string& name) {
        static_assert(std::is_enum_v<E>, "Template argument E must be an enum");

        auto table = state["Enum"].get_or_create<sol::table>();
        constexpr std::size_t count = magic_enum::enum_count<E>();

        register_enum_impl<E>(table, name, std::make_index_sequence<count>{});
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

inline void LuaSol_setInstanceRoot(Instance* Root) {
    sol::state& state = RawLuaSolVM::get_shared_lua();
    state["game"] = InstancePointer{ Root->InstanceID };
}