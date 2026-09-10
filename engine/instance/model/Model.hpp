#pragma once

#include "../Instance.hpp"
#include "../InstancePointer.hpp"
#include "../part/BasePart.hpp"
#include "../../packets.hpp"

#include <string>
#include <optional>

class Model : public Instance {
	protected:
		void forceChangeOwner(Instance* i, std::optional<Instance*> owner = std::nullopt) {
			for (Instance* ch : i->children) {
				ch->Owner = owner.value_or(nullptr);
				if (ch->Owner) {
					ch->OwnerID = ch->Owner->InstanceID;
				}
				forceChangeOwner(ch, owner);
			}
		}
	public:
		BasePart* PrimaryPart = nullptr;
		InstancePointer primarypart{0};

		BasePart* getPrimaryPart() {
			if (PrimaryPart) return PrimaryPart;

			BasePart* result = dynamic_cast<BasePart*>(primarypart.resolve());

			PrimaryPart = result;
			return result;
		}

		Model() : Instance() {
			//className = "Model";
			classNames.push_back("Model");
			setProperty<std::string>(PropertyID::Name, "Model");

			registerProperty(PropertyID::PrimaryPart, &Model::primarypart);
			this->onOwnerChanged.connect([this](std::optional<Instance*> owner = std::nullopt) {
				forceChangeOwner(this, owner);
			});
			this->onPropertyChanged.connect([this](PropertyID key, std::string whoami) {
				if (key == PropertyID::PrimaryPart) {
					// Просто убираем кешированное значение
					// Если кому-то нужен в будущем запрос на получение нового PrimaryPart,
					// класс просто автоматически найдет и вернет
					PrimaryPart = nullptr;
				}
			});
		}
};