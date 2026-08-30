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

PropertyValue readPropertyValue(BinaryReader& reader, StrictPropertyType type) {
    switch (type) {
        case StrictPropertyType::Integer:
            return reader.read<int>();

        case StrictPropertyType::Float:
            return reader.read<float>();

        case StrictPropertyType::Bool:
            return reader.read<uint8_t>() != 0;

        case StrictPropertyType::String:
            return reader.readString();

        case StrictPropertyType::InstancePointer: {
            uint64_t InstanceID = reader.read<uint64_t>();
            return InstancePointer{ InstanceID };
        }

        case StrictPropertyType::BinaryOrText: {
            uint8_t t = reader.read<uint8_t>();
            //std::variant<std::vector<uint8_t>, std::string> data;

            switch (t) {
                case 1:
                    //std::string data = reader.readString();
                    return BinaryOrText{t,reader.readString()};
                    break;
                case 0:
                    //std::vector<uint8_t> data = reader.readRawBinary();
                    return BinaryOrText{t,reader.readRawBinary()};
                    break;
            }
            //return BinaryOrText{t,data};
        }
        
        case StrictPropertyType::Vector3: {
            float x = reader.read<float>();
            float y = reader.read<float>();
            float z = reader.read<float>();
            return Vec3{x, y, z};
        }

        case StrictPropertyType::CFrame: {
            float px = reader.read<float>();
            float py = reader.read<float>();
            float pz = reader.read<float>();
            /*float pitch = reader.read<float>();
            float yaw = reader.read<float>();
            float roll = reader.read<float>();*/

            float rx = reader.read<float>();
            float ry = reader.read<float>();
            float rz = reader.read<float>();
            float rw = reader.read<float>();

            return CFrame{Vec3{px, py, pz}, Rotation{rx, ry, rz, rw}};
        }

        case StrictPropertyType::Rotation: {
            float x = reader.read<float>();
            float y = reader.read<float>();
            float z = reader.read<float>();
            float w = reader.read<float>();
            return Rotation{x, y, z, w};
        }

        case StrictPropertyType::Color: {
            uint8_t fromBytes = reader.read<uint8_t>();
            if (fromBytes) {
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
        }

        default:
            return nullptr;
    }
}

void writePropertyValue(BinaryPacket& b, const PropertyValue& prop, StrictPropertyType type) {
    // auto st = magic_enum::enum_name(type);
    // std::cout << "[System] Converting " << st << " to binary :D" << std::endl;

    switch (type) {
        case StrictPropertyType::Integer: b.write(std::get<int>(prop)); break;
        case StrictPropertyType::Float:   b.write(std::get<float>(prop)); break;
        case StrictPropertyType::Bool:    b.write((uint8_t)std::get<bool>(prop)); break;
        case StrictPropertyType::String:  b.writeString(std::get<std::string>(prop)); break;
        case StrictPropertyType::InstancePointer: {
            auto& p = std::get<InstancePointer>(prop);
            uint64_t id = p.InstanceID;
            b.write(id);
            break;
        }
        case StrictPropertyType::BinaryOrText: {
            //std::cout << "[System] Serializing BinaryOrText... ";
            auto& p = std::get<BinaryOrText>(prop);

            // Я уже полдня пытаюсь отследить ошибку std::get
            // но самое странное, что я нигде не могу его найти
            // она... просто меня победила
            // Я сейчас определил, что краш происходит после вероятной сериализации BinaryOrText
            // но погоди... всмысле

            // Я попробую отчаянный метод... просто скопировать значение
            // Потому что у меня больше не получается ничего изменить
            //auto p = std::get<BinaryOrText>(prop);

            // Это не помогло...

            uint8_t t = p.type;
            b.write(t);

            switch (t) {
                case 1:
                    b.writeString(p.getString());
                    break;
                case 0:
                    b.writeRawBinary(p.getBinary());
                    break;
            }
            //std::cout << "OKAY :33" << std::endl;
            break; // <- я дебил, я забыл добавить его. я ебанный день пытался найти баг, 
                    // пока я не скинул код нейросети
                    // да, такой себе из меня разработчик...
        }
        case StrictPropertyType::Vector3: {
            auto& v = std::get<Vec3>(prop);
            b.write(v.x); b.write(v.y); b.write(v.z);
            break;
        }
        case StrictPropertyType::CFrame: {
            auto& cf = std::get<CFrame>(prop);
            b.write(cf.position.x); b.write(cf.position.y); b.write(cf.position.z);
            //b.write(cf.rotation.pitch); b.write(cf.rotation.yaw); b.write(cf.rotation.roll);
            b.write(cf.rotation.x); b.write(cf.rotation.y); b.write(cf.rotation.z); b.write(cf.rotation.w);
            break;
        }
		
        case StrictPropertyType::Rotation: {
            auto& d = std::get<Rotation>(prop);
			b.write(d.x);b.write(d.y);b.write(d.z);b.write(d.w);
			break;
		}

        case StrictPropertyType::Color: {
            auto& d = std::get<Color4>(prop);
			//b.write(d.r);b.write(d.g);b.write(d.b);b.write(d.a);

            b.write<uint8_t>(d.fromBytes ? 1 : 0);

            if (d.fromBytes) {
                // Если инициализация пришла из байтов
                // Ради экономии можно отправить просто байтами числа от 0 до 256
                uint8_t _r,_g,_b,_a;
                d.toBytes(_r,_g,_b,_a);
                b.write(_r);b.write(_g);b.write(_b);b.write(_a);
            } else {
                b.write(d.r);b.write(d.g);b.write(d.b);b.write(d.a);
            };

			break;
		}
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
        std::cout << "[Deserializer] ERROR: Unknown instance id" << std::to_string((uint64_t)classId) << std::endl;
        return nullptr;
    }

    //obj->InstanceID = instanceID;
    obj->OwnerID = ownerID;

    // 3. Считываем и применяем свойства
    uint16_t propertyCount = reader.read<uint16_t>();
    for (uint16_t i = 0; i < propertyCount; ++i) {
        PropertyID propID = static_cast<PropertyID>(reader.read<uint16_t>());
        StrictPropertyType propType = static_cast<StrictPropertyType>(reader.read<uint8_t>());

        PropertyValue val = readPropertyValue(reader, propType);
        
        // false — чтобы изменение свойств при инициализации мира не пыталось реплицироваться обратно на сервер
        obj->setProperty(propID, val, true); 
    }

    // 4. Рекурсивно считываем и добавляем детей
    uint16_t childCount = reader.read<uint16_t>();
    for (uint16_t i = 0; i < childCount; ++i) {
        Instance* child = deserializeInstanceRecursive(reader);
        if (child) {
            // false — не вызываем события репликации/модификации при сборке дерева
            obj->appendChild(*child, true); 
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
    auto& props = i->getPropertiesName();
    // Пишем количество свойств. uint16_t хватит за глаза
    b.write((uint16_t)props.size()); 
    
    for (auto const& [id, value] : props) {
        // Записываем ID свойства (это enum)
        b.write((uint16_t)id); 
        
        // Записываем ТИП свойства перед значением. 
        // Это КРИТИЧНО для клиента, чтобы он знал, как парсить variant!
        StrictPropertyType pType = i->PropertiesData[id].type;
        b.write((uint8_t)pType); 

        writePropertyValue(b, value, pType);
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
            obj->setProperty(it.key(), string_to_property(it.value()), false);
        }
    }
    
    // Рекурсия по детям
    if (j.contains("Children")) {
        for (auto const& childJson : j["Children"]) {
            Instance* child = dInstance(childJson);
            if (child) {
                obj->appendChild(*child, true); // appendChild корректно свяжет Parent/Child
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