#pragma once

#include <iostream>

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
#include "assetmanager/assetmanager.hpp"
#include "character/Character.hpp"
#include "character/CharacterManagerService.hpp"
#include "light/BaseLight.hpp"
#include "script/Script.hpp"

#define REGISTER_CLASS(T) \
    InstanceFactory::getInstance().registerClass(#T, []() { return new T(); })


bool loaded = false;
void loadInstanceClasses() {
	if (loaded) return;
	loaded = true; // В целом даже если ничо и не выйдет, в любом случае ничо не поменяю через repl

	REGISTER_CLASS(Instance);
	// REGISTER_CLASS(BasePart);
	REGISTER_CLASS(Model);
	REGISTER_CLASS(World);
	REGISTER_CLASS(Part);
	REGISTER_CLASS(MeshPart);
	REGISTER_CLASS(Constraint);
	REGISTER_CLASS(Weld);
	REGISTER_CLASS(Game);
	REGISTER_CLASS(UserInputService);
	REGISTER_CLASS(Player);
	REGISTER_CLASS(Players);
	REGISTER_CLASS(PlayerCamera);
	REGISTER_CLASS(Lighting);
	REGISTER_CLASS(TheAnotherInstance);
	REGISTER_CLASS(AssetManager);
	REGISTER_CLASS(Character);
	REGISTER_CLASS(CharacterManagerService);
	REGISTER_CLASS(PointLight);
	REGISTER_CLASS(SpotLight);
	REGISTER_CLASS(Script);
    // factory.registerClass("Part", []() { return new Part(); });

	std::cout << "[System] MipuWorld core instances is now initiliazed OvO" << std::endl;
}