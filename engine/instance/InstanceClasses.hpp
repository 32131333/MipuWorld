#pragma once

#include <iostream>
#include <cstdint>

#include "Instance.hpp"
#include "InstanceFactory.hpp"

// Наследники
#include "TheAnotherInstance.hpp"
#include "part/BasePart.hpp"
#include "model/Model.hpp"
#include "game/World.hpp"
#include "game/Game.hpp"
#include "game/Player.hpp"
#include "game/PlayerCamera.hpp"
#include "game/UserInputService.hpp"
#include "constraint/Constraint.hpp"
#include "constraint/Weld.hpp"
#include "character/Character.hpp"
#include "character/CharacterManagerService.hpp"
#include "light/BaseLight.hpp"
#include "script/Script.hpp"
#include "client/ClientOutputOptions.hpp"
#include "skinning/SkinningBone.hpp"
#include "skinning/Morph.hpp"
#include "values/FloatValue.hpp"
#include "values/IntValue.hpp"
#include "values/StringValue.hpp"

// Список всех валидных в движке инстансы
// Для того, чтобы несколько раз заполнить список с инстансами, я буду регистрировать с помощью макросов
#define INSTANCE_LEGAL_CLASS_LIST \
	X(Instance) \
	X(Model) \
	X(World) \
	X(Part) \
	X(MeshPart) \
	X(Weld) \
	X(Game) \
	X(UserInputService) \
	X(Player) \
	X(Players) \
	X(PlayerCamera) \
	X(Lighting) \
	X(Character) \
	X(CharacterManagerService) \
	X(PointLight) \
	X(SpotLight) \
	X(Script) \
	X(ClientOutputOptions) \
	X(SkinningBone) \
	X(Morph) \
	X(FloatValue) \
	X(IntValue) \
	X(StringValue)


#define REGISTER_CLASS(T) \
    InstanceFactory::getInstance().registerClass(InstanceClassID::T, []() { return new T(); })

// Перечисление будет автоматически заполняться
enum class InstanceClassID : uint16_t {
#define X(name) name,
    INSTANCE_LEGAL_CLASS_LIST
#undef X
};



// Различные другие подклассы MipuWorld
// После всего можно попробовать включить вот так
#include "../scripting/LuaSol_finalize.hpp"



inline bool loaded = false;
inline void loadInstanceClasses() {
	if (loaded) return;
	loaded = true;

	// Регистрация происходит автоматически при помощи магии макрософ
#define X(name) REGISTER_CLASS(name);
    INSTANCE_LEGAL_CLASS_LIST
#undef X

    // factory.registerClass("Part", []() { return new Part(); });


	LuaSol_finalize();

	std::cout << "[System] MipuWorld core is now initiliazed OvO" << std::endl;
}







// Реализация фолбэка
#include "magic_enum.hpp"

inline Instance* InstanceFactory::create(const std::string& className, uint64_t a) {
    auto cls = magic_enum::enum_cast<InstanceClassID>(className);
    if (cls.has_value()) {
        return create(cls.value(), a);
    } else {
        std::cout << "[System] There no Instance named as " << className << "! :<" << std::endl;
        return nullptr;
    }
}