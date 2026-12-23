#pragma once

#include <cstdint>
#include <variant>

#include "Instance.hpp"
#include "InstancePointer.hpp"
#include "InstanceFactory.hpp"
#include <nlohmann/json.hpp>

#include "../binarypackets.hpp"

#include "magic_enum.hpp"

#include "Instance.hpp"






namespace BinaryPropertyWR { // Binary Property Write & Read
template<class> inline constexpr bool always_false_v = false;

template<typename T>
T readBinaryDataBy(BinaryReader& reader) {
    if constexpr (std::is_same_v<T, CFrame>) {
        float px = reader.read<float>();
        float py = reader.read<float>();
        float pz = reader.read<float>();

        float rx = reader.read<float>();
        float ry = reader.read<float>();
        float rz = reader.read<float>();
        float rw = reader.read<float>();

        return CFrame{Vec3{px, py, pz}, Rotation{rx, ry, rz, rw}};
    } else if constexpr (std::is_same_v<T, Vec3>) {
        // Трёхмерный вектор
        float x = reader.read<float>();
        float y = reader.read<float>();
        float z = reader.read<float>();

        return Vec3{x,y,z};
    } else if constexpr (std::is_same_v<T, Rotation>) {
        // Кватернион, а также близкий родственник четырёхзначного вектора
        float x = reader.read<float>();
        float y = reader.read<float>();
        float z = reader.read<float>();
        float w = reader.read<float>();

        return Rotation{x,y,z,w};
    } else if constexpr (std::is_same_v<T, InstancePointer>) {
        // Передаётся только uint64_t
        return InstancePointer{ reader.read<uint64_t>() };
    } else if constexpr (std::is_same_v<T, Color4>) {
        // Цвет. Близкий родственник четырёхзначного вектора, но не настолько
        uint8_t fromBytes = reader.read<uint8_t>();
        if (fromBytes) {
            // Если пришёл из HEX, лучше передавать, как целые
            uint8_t r = reader.read<uint8_t>();
            uint8_t g = reader.read<uint8_t>();
            uint8_t b = reader.read<uint8_t>();
            uint8_t a = reader.read<uint8_t>();
            return Color4{r, g, b, a};
        } else {
            float r = reader.read<float>();
            float g = reader.read<float>();
            float b = reader.read<float>();
            float a = reader.read<float>();
            return Color4::fromFloats(r, g, b, a);
        }
    } /* И обычные типы */ else if constexpr(std::is_same_v<T, std::string>) {
        // Нормальная строка
        // Но размером в максимальное значение беззнакового 16-битного числа
        
        return reader.readString();
    } else if constexpr(std::is_same_v<T, bool>) {
        // Булеан
        // Хотя и кодируется буквально одним битом
        // Но обычно занимает 1 байт

        return reader.read<uint8_t>() != 0;
    } else if constexpr(std::is_same_v<T, int>) {
        // Или int32_t
        return reader.read<int>();
    } else if constexpr(std::is_same_v<T, unsigned int>) {
        // Или int32_t
        return reader.read<unsigned int>();
    } else if constexpr(std::is_same_v<T, int8_t>) {
        return reader.read<T>();
    } else if constexpr(std::is_same_v<T, uint8_t>) {
        return reader.read<T>();
    } else if constexpr(std::is_same_v<T, int16_t>) {
        return reader.read<T>();
    } else if constexpr(std::is_same_v<T, uint16_t>) {
        return reader.read<T>();
    } else if constexpr(std::is_same_v<T, int64_t>) {
        return reader.read<T>();
    } else if constexpr(std::is_same_v<T, uint64_t>) {
        return reader.read<T>();
    } else if constexpr(std::is_same_v<T, float>) {
        return reader.read<float>();
    } else if constexpr(std::is_same_v<T, double>) {
        return reader.read<double>();
    } else {
        static_assert(always_false_v<T>, "readBinaryDataBy: I dont know what is this. Its mean I cant read this type from network packet");
    }
    return T{}; // Чтобы компилятор не жаловался
}


template<typename T>
void writePropertyToPacketByType(BinaryPacket& b, const T& prop) {
    // b.write является шаблонным
    // но, скорее всего, компилятор сам подберёт тип из шаблонной для шаблонной

    // Базовые типы
    if constexpr (std::is_same_v<T, int>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, unsigned int>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, int8_t>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, uint8_t>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, int16_t>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, uint16_t>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, int64_t>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, uint64_t>) b.write<T>(prop);
    else if constexpr (std::is_same_v<T, float>) b.write(prop);
    else if constexpr (std::is_same_v<T, double>) b.write(prop);
    else if constexpr (std::is_same_v<T, bool>) b.write<uint8_t>(prop ? 1 : 0);
    else if constexpr (std::is_same_v<T, std::string>) b.writeString(prop);

    // Типы самого приложения
    else if constexpr (std::is_same_v<T, InstancePointer>) b.write(prop.InstanceID);
    else if constexpr (std::is_same_v<T, CFrame>) {
        b.write(prop.position.x); b.write(prop.position.y); b.write(prop.position.z);
        b.write(prop.rotation.x); b.write(prop.rotation.y); b.write(prop.rotation.z); b.write(prop.rotation.w);
    }
    else if constexpr (std::is_same_v<T, Vec3>) {
        b.write(prop.x); b.write(prop.y); b.write(prop.z);
    }
    else if constexpr (std::is_same_v<T, Rotation>) {
        b.write(prop.x); b.write(prop.y); b.write(prop.z); b.write(prop.w);
    }
    else if constexpr (std::is_same_v<T, Color4>) {
        b.write<uint8_t>(prop.fromBytes ? 1 : 0);

        if (prop.fromBytes) {
            // Если инициализация пришла из байтов
            // Ради экономии можно отправить просто байтами числа от 0 до 255
            uint8_t _r,_g,_b,_a;
            prop.toBytes(_r,_g,_b,_a);
            b.write(_r);b.write(_g);b.write(_b);b.write(_a);
        } else {
            b.write(prop.r);b.write(prop.g);b.write(prop.b);b.write(prop.a);
        };
    }
    else {
        static_assert(always_false_v<T>, "writePropertyToPacketByType: I dont know what is this. Its mean I cant write this type to network packet and replicate it");
    }
}

// Более высокая абстрация
void writeProperty(BinaryPacket& b, Instance* i, const PropertyData& data) {
    const StrictPropertyType& type = data.type;

    // i->getProperty должен вернуть адрес переменной
    // и без никаких std::get и копирования, прочем
    // Поэтому в аргументах нужен сам инстанс

    #define WriteAs(Type) \
        writePropertyToPacketByType(b, *i->getProperty<Type>(data, true)); \
        break

    switch (type) {
        case StrictPropertyType::Integer: WriteAs(int);
        case StrictPropertyType::UnsignedInteger: WriteAs(unsigned int);
        case StrictPropertyType::Integer8: WriteAs(int8_t);
        case StrictPropertyType::UnsignedInteger8: WriteAs(uint8_t);
        case StrictPropertyType::Integer16: WriteAs(int16_t);
        case StrictPropertyType::UnsignedInteger16: WriteAs(uint16_t);
        case StrictPropertyType::Integer64: WriteAs(int64_t);
        case StrictPropertyType::UnsignedInteger64: WriteAs(uint64_t);
        case StrictPropertyType::Float: WriteAs(float);
        case StrictPropertyType::Double: WriteAs(double);
        case StrictPropertyType::Bool: WriteAs(bool);
        case StrictPropertyType::String: WriteAs(std::string);
        case StrictPropertyType::CFrame: WriteAs(CFrame);
        case StrictPropertyType::Vector3: WriteAs(Vec3);
        case StrictPropertyType::Rotation: WriteAs(Rotation);
        case StrictPropertyType::Color: WriteAs(Color4);
        case StrictPropertyType::InstancePointer: WriteAs(InstancePointer);
        default: {
            throw std::runtime_error("writeProperty: idk what this is type");
            break;
        }
    }
    
    #undef WriteAs
}

void readProperty(BinaryReader& r, Instance* i, const PropertyID& key, const PropertyData& data) {
    const StrictPropertyType& type = data.type;

    #define ReadAs(Type) \
        i->setProperty<Type>(key, readBinaryDataBy<Type>(r), true, true, "sync"); \
        break

    switch (type) {
        case StrictPropertyType::Integer: ReadAs(int);
        case StrictPropertyType::UnsignedInteger: ReadAs(unsigned int);
        case StrictPropertyType::Integer8: ReadAs(int8_t);
        case StrictPropertyType::UnsignedInteger8: ReadAs(uint8_t);
        case StrictPropertyType::Integer16: ReadAs(int16_t);
        case StrictPropertyType::UnsignedInteger16: ReadAs(uint16_t);
        case StrictPropertyType::Integer64: ReadAs(int64_t);
        case StrictPropertyType::UnsignedInteger64: ReadAs(uint64_t);
        case StrictPropertyType::Float: ReadAs(float);
        case StrictPropertyType::Double: ReadAs(double);
        case StrictPropertyType::Bool: ReadAs(bool);
        case StrictPropertyType::String: ReadAs(std::string);
        case StrictPropertyType::CFrame: ReadAs(CFrame);
        case StrictPropertyType::Vector3: ReadAs(Vec3);
        case StrictPropertyType::Rotation: ReadAs(Rotation);
        case StrictPropertyType::Color: ReadAs(Color4);
        case StrictPropertyType::InstancePointer: ReadAs(InstancePointer);
        default: {
            throw std::runtime_error("readProperty: idk what this is type");
            break;
        }
    }

    #undef ReadAs
}
}









Instance* deserializeInstanceRecursive(BinaryReader& reader) {
    // 1. Читаем заголовок объекта
    InstanceClassID classId = (InstanceClassID)reader.read<uint16_t>();
    uint64_t instanceID = reader.read<uint64_t>();
    uint64_t ownerID = reader.read<uint64_t>();

    // 2. Создаем пустой объект нужного класса через фабрику
    Instance* obj = InstanceFactory::getInstance().create(classId, instanceID);
    if (!obj) {
        std::cout << "[Deserializer] ERROR: Unknown instance class id" << std::to_string((uint16_t)classId) << std::endl;
        return nullptr;
    }

    //obj->InstanceID = instanceID;
    obj->OwnerID = ownerID;

    // 3. Считываем и применяем свойства
    uint16_t propertyCount = reader.read<uint16_t>();
    for (uint16_t i = 0; i < propertyCount; ++i) {

        // Нулевое доверие
        // если std::varitant позволял слепо поставить другой тип
        // К сожалению, здесь нельзя
        // Хотя клиент заранее всегда знал строгий тип
        
        PropertyID propID = static_cast<PropertyID>(reader.read<uint16_t>());
        const PropertyData& data = obj->getPropertyData(propID);

        BinaryPropertyWR::readProperty(reader, obj, propID, data);
    }

    // 4. Рекурсивно считываем и добавляем детей
    uint16_t childCount = reader.read<uint16_t>();
    for (uint16_t i = 0; i < childCount; ++i) {
        Instance* child = deserializeInstanceRecursive(reader);
        if (child) {
            // false — не вызываем события репликации/модификации при сборке дерева
            obj->appendChild(child, true); 
        }
    }

    return obj;
}

void serializeInstanceRecursive(Instance* i, BinaryPacket& b) {
    if (!i || i->local) return;

    // 1. Айди класса, записанная фабрикой
    b.write((uint16_t)i->InstanceClassID); 
    
    // 2. Идентификаторы
    b.write(i->InstanceID);
    // Важно: если OwnerID пустой, writeString должен записать 0 (uint8_t или uint16_t длины)
    b.write(i->OwnerID); 

    // 3. Свойства
    auto& props = i->getPropertiesData();
    // Пишем количество свойств. uint16_t хватит за глаза
    b.write((uint16_t)props.size()); 
    
    for (auto const& [id, data] : props) {
        // Записываем ID свойства (это enum)
        b.write((uint16_t)id); 

        /*
        
        // Записываем ТИП свойства перед значением. 
        // Это КРИТИЧНО для клиента, чтобы он знал, как парсить variant!
        StrictPropertyType pType = i->PropertiesData[id].type;
        b.write((uint8_t)pType); 

        writePropertyValue(b, value, pType);
        */

        BinaryPropertyWR::writeProperty(b, i, data);
    }

    // 4. Дети (Рекурсия)
    uint16_t childCount = 0;
    for (auto c : i->children) {
        if (c && !c->local) childCount++;
    }
    
    b.write(childCount);
    for (auto c : i->children) {
        if (c && !c->local) {
            serializeInstanceRecursive(c, b);
        }
    }
}






// Десериализизатор из JSON
Instance* dInstance(const nlohmann::json& j) {
    std::string className = j["ClassName"];
    Instance* obj = InstanceFactory::getInstance().create(className, j.value("InstanceID", 0ULL) );
    
    if (!obj) return nullptr;

    //if (j.contains("InstanceID")) j.at("InstanceID").get_to(obj->InstanceID);
    if (j.contains("ParentID")) j.at("ParentID").get_to(obj->ParentID); // Это поле обновится при appendChild, но для верности оставляем
    if (j.contains("OwnerID")) j.at("OwnerID").get_to(obj->OwnerID); // В случае присутствия этого поля, Owner лениво прогрузится

    // Загружаем свойства
    if (j.contains("Properties")) {
        for (auto it = j["Properties"].begin(); it != j["Properties"].end(); ++it) {
            // Используем твою функцию string_to_property из Instance.hpp
            //obj->setProperty(it.key(), string_to_property(it.value()), false);

            #define set(TYPE, Type) \
                case StrictPropertyType::TYPE: obj->setProperty<Type>(key, string_to_property<Type>(it.value()), false); break

            const auto& keyName = it.key();
            auto eid = magic_enum::enum_cast<PropertyID>(keyName);
            if (eid.has_value()) { 
                const auto& key = eid.value();
                const auto& propData = obj->getPropertyData(key);
                switch (propData.type) {
                    set(CFrame, CFrame);
                    set(Color, Color4);
                    set(Vector3, Vec3);
                    set(Rotation, Rotation);
                    set(Integer, int);
                    set(UnsignedInteger, unsigned int);
                    set(Integer8, int8_t);
                    set(UnsignedInteger8, uint8_t);
                    set(Integer16, int16_t);
                    set(UnsignedInteger16, uint16_t);
                    set(Integer64, int64_t);
                    set(UnsignedInteger64, uint64_t);
                    set(Float, float);
                    set(Double, double);
                    set(Bool, bool);
                    set(String, std::string);
                }
            } 
            
            #undef set
        }
    }
    
    // Рекурсия по детям
    if (j.contains("Children")) {
        for (auto const& childJson : j["Children"]) {
            Instance* child = dInstance(childJson);
            if (child) {
                obj->appendChild(child, true); // appendChild корректно свяжет Parent/Child
            }
        }
    }
    
    return obj;
}

Instance* InstanceFromString(std::string s) {
    try {
        return dInstance(nlohmann::json::parse(s));
    } catch (...) { // Добавили три точки в catch
        return nullptr;
    }
}