#pragma once


#include <string>
#include <vector>
#include <cstdint>
#include <cstring>

// с++23
#include <bit>
#include <concepts>

/*

Простой пакет, например, изменение свойств:

Instance* i = 0x...;
PropertyID key = PropertyID::CoolProperty;
CFrame cf{0,0,0,0,0,0};

BinaryPacket b;
b.write(ServerPacketType::INSTANCE_MUTATION);
b.writeString(i->InstanceID);
b.write(key);

b.write(CFrameBinary{
    cf.position.x, cf.position.y, cf.position.z,
    cf.rotation.x, cf.rotation.y, cf.rotation.z
});

Отправка по ENet

ENetPacket* packet = enet_packet_create(b.buffer.data(), b.buffer.size(), ...);
broadcastPacketRaw(packet);



Десериализация:

ENetPacket* p = ...;

(Если я точно понял, то ptr++ мы смещаем адрес памяти на единицу, где мы можем получить следующий
байт из пакета. Оператор * выполняется в последнюю очередь, и мы достаем значение из памяти)

uint8_t* ptr = p->data;
uint8_t packetID = *ptr++;

(Допустим тоже самое, что и ServerPacketType::INSTANCE_MUTATION)
(Получаем размер строки и ищем саму строку)

uint8_t idLen = *ptr++;
std::string instanceID((char*)ptr, idLen);

ptr += idLen; // Смещаемся на размер строки вперёд

uint8_t key = *ptr++;

(Тут опасно: для свойства нам нужно достать тип получаемого контента, чтобы определить размер
забираемого бинара. Предположим, программе известно, что это CFrame)

CFrameBinary* b = reinterpret_cast<CFrameBinary*>(ptr);
CFrame unb = {
    b.position.x, b.position.y, b.position.z,
    b.rotation.x, b.rotation.y, b.rotation.z
};

(Или оператор * срабатывает первее? Надо узнать)
(Я думаю, стоит заменить ServerPacketType::INSTANCE_MUTATION на ServerPacketType::BULK_INSTANCE_MUTATION)
(Крч я скинул код чат-ассистенту, тот сказал, что разыменовыние, или как там, происходит до инкремента, всмысле прыжка на байт)

*/


/*
#pragma pack(push, 1)

struct Vec3Binary {
    float x, y, z;
};

struct RotationBinary {
    float x, y, z;
};

struct Color4Binary {
    uint8_t r, g, b, a;
};

struct CFrameBinary {
    Vec3Binary position;
    RotationBinary rotation;
};

struct InstancePointerBinary {
    uint64_t InstanceID;
};

#pragma pack(pop)

Не используется
*/

template<typename B>
static constexpr B _BinaryToNetwork(B value) noexcept {
    if constexpr (std::endian::native == std::endian::little) {
        if constexpr (std::integral<B>) {
            return std::byteswap(value);
        }
        else if constexpr (sizeof(B) == 4) {
            auto integral = std::bit_cast<uint32_t>(value);
            return std::bit_cast<B>(std::byteswap(integral));
        }
        else if constexpr (sizeof(B) == 8) {
            auto integral = std::bit_cast<uint64_t>(value);
            return std::bit_cast<B>(std::byteswap(integral));
        }
        else {
            return value;
        }
    }
    return value;
}

class BinaryPacket {
public:
    std::vector<uint8_t> buffer;

    template<typename T>
    void write(const T& value) {
        T networkValue = _BinaryToNetwork(value);
        const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&networkValue);
        buffer.insert(buffer.end(), ptr, ptr + sizeof(T));
    }

    void writeRawBinary(const std::vector<uint8_t>& anotherBuffer) {
        if (anotherBuffer.size() > 0xFFFF) {
            throw std::runtime_error("BinaryPacket: Raw Binary too large for uint16_t length prefix!");
        }
        uint16_t len = static_cast<uint16_t>(anotherBuffer.size());
        write(len);
        buffer.insert(buffer.end(), anotherBuffer.begin(), anotherBuffer.end());
    }

    void writeString(const std::string& str) {
        if (str.size() > 0xFFFF) {
            throw std::runtime_error("BinaryPacket: String too large for uint16_t length prefix!");
        }
        uint16_t len = static_cast<uint16_t>(str.size());
        write(len);
        buffer.insert(buffer.end(), str.begin(), str.end());
    }
};

class BinaryReader {
private:
    const uint8_t* buffer;
    size_t size;
    size_t offset;
    bool brokenOrEnded;
public:
    BinaryReader(const uint8_t* data, size_t dataSize) 
        : buffer(data), size(dataSize), brokenOrEnded(dataSize == 0), offset(0) {}

    template<typename T>
    T read() {
        if (offset + sizeof(T) > size) {
            brokenOrEnded = true;
            throw std::runtime_error("BinaryReader: Out of bounds read!");
        }
        T value;
        std::memcpy(&value, buffer + offset, sizeof(T));
        offset += sizeof(T);
        if (offset >= size) brokenOrEnded = true;
        //return value;
        return _BinaryToNetwork(value);
    }

    std::vector<uint8_t> readRawBinary() {
        uint16_t length = read<uint16_t>();
        if (length == 0) return std::vector<uint8_t>();
        if (offset + length > size) {
            brokenOrEnded = true;
            throw std::runtime_error("BinaryReader: Out of bounds raw binary read!");
        }
        
        std::vector<uint8_t> result(buffer + offset, buffer + offset + length);
        
        offset += length; 
        return result;
    }

    std::string readString() {
        uint16_t length = read<uint16_t>(); // Должно быть строго uint16_t
        if (length == 0) return "";
        if (offset + length > size) {
            brokenOrEnded = true;
            throw std::runtime_error("BinaryReader: Out of bounds string read!");
        }
        std::string str(reinterpret_cast<const char*>(buffer + offset), length);
        offset += length;
        return str;
    }

    size_t getOffset() const { return offset; }
    size_t getSize() const { return size; }
    bool isEndedOrBroken() const { return brokenOrEnded; }
};