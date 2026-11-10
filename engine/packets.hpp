#pragma once


#include <cstdint>

struct PacketData {
    uint8_t id;
    std::vector<uint8_t> payload;
};

enum ServerPacketType : uint8_t {
    WORLD_FULL_DATA = 1,
    INSTANCE_MUTATION = 2,
    INSTANCE_CHILD_MOVE = 3,
    INSTANCE_CREATE = 4,
    INSTANCE_OWNER_CHANGE = 5,
    HEWWO_MY_CUTE_PLAYER = 6
};

enum ClientPacketType : uint8_t {
    HEWWO = 1,
    REPLICATE_INSTANCE_MUTATION = 2
};


// Все значения свойств
enum class PropertyID : uint8_t {
    Name,
    CFrame, Position, Direction,
    Size, Anchored, Color, Velocity, RotVelocity, AngularFactor, Mass, Shape, Emissive,
    Roughness, Specular, Metalness, Friction, Restitution, CanCollide,
    Asset, ForcePhysicsBodyToPrimitive,
    PrimaryPart,
    Gravity, Time, Brightness, SkyColor, FogEnabled, FogColor, FogStart, FogEnd, OutdoorAmbient,
    PinnedTo, Distance, FreecamSpeed, Mode, Sensitivity, FOV,
    Character,
    Part0, Part1,
    Health, MaxHealth, RegenerationSpeed, WalkSpeed, RunSpeedMultipler, JumpPower,
    HorizonColor, Camera,
    Intensity, Radius, EnableWorldLight, WorldLightColor, WorldLightHeadingDegrees,
    AmbientOcclusion, InnerCutoff, OuterCutoff, CollisionShapeType,
    Content, Enabled, Side,
    DayCycle, SunEnabled, MorningOrMidnightHorizonColor, Shadows,
    Indice, Bloom,
    Value, Index
};

enum class StrictPropertyType : uint8_t {
    String, CFrame, Vector3, Rotation, Null, Color,
    Float, Bool, Integer, InstancePointer, BinaryOrText
};


/*
// Мутация и перемещение

// Причина мутации свойств инстанса
enum class InstanceMutationReason : uint8_t {
    Idk, // Значение по умолчанию, если не дано
    PhysTick, // Изменено в результате тика физического движка
    Event, // Изменено в результате тика любого другого инстанса
    Scripted // Мутацция вызвана скриптом
};

enum class InstanceMoveReason : uint8_t {
    Moved, // Перемещён внутри древа
    Removed, // Удалён из древа, где корнем становится тот, кто принимает событие
    Created // Инстанс появился в древе
};

*/

enum class ClientOutputBackend : uint8_t {
    Auto,
    OpenGL,
    DirectX11,
    DirectX12,
    Vulkan,
    Metal,
    OpenGLES
};

// Что тебе точно нужно знать?
// 1. Не добавляй значения в середину строк, если ты не собираешься устраивать обратную поддержку
// 2. uint8_t поддерживает до 255 значений, а uint32_t где-то 4 миллиона или милилард, забыл
// 3. Константные значения лучше преобразовывать в числовые перечисления
