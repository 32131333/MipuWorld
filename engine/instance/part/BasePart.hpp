#pragma once

#include "../Instance.hpp"
#include "../Transformable/Transformable.hpp"
#include "../assetmanager/assetmanager.hpp"
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_set>

#include "../../structures/coords.hpp"
#include "../../structures/color.hpp"

struct PartTouchedInfo {
	Instance* p1 = nullptr;
	Instance* p2 = nullptr;
	std::vector<Vec3> in1;
	std::vector<Vec3> in2;
	Vec3 worldSpaceNormal{0.0, 0.0, 0.0};
	float penetrationDepth = 0.0;
};

class BasePart : public Transformable {
	public:
		std::vector<Instance*> Constraints;
		std::unordered_set<uint64_t> Touching;

		Signal<Instance*, PartTouchedInfo> touched;
		Signal<Instance*> untouched;

		BasePart() : Transformable() {
			//className = "BasePart";
			classNames.push_back("BasePart");
			
			//registerProperty(PropertyID::CFrame, CFrame::zero(), PropertyData{ true, true });
			setProperty(PropertyID::Size, Vec3{10, 5, 2});

			registerProperty(PropertyID::Anchored, false);
			registerProperty(PropertyID::CanCollide, true);
			registerProperty(PropertyID::Color, Color4::zero());

			
			registerProperty(PropertyID::Velocity, Vec3::zero(), PropertyData{ false, true });
			registerProperty(PropertyID::RotVelocity, Vec3::zero(), PropertyData{ false, true });
			registerProperty(PropertyID::AngularFactor, Vec3{1.0f, 1.0f, 1.0f});

			registerProperty(PropertyID::Mass, 1.0f);
			registerProperty(PropertyID::Shape, 0);

			// Материал / Визуальные свойства материала
			registerProperty(PropertyID::Emissive,  0.0f); // R, X
			registerProperty(PropertyID::Roughness, 0.0f); // G, Y
			registerProperty(PropertyID::Specular,  0.0f); // B, Z
			registerProperty(PropertyID::Metalness, 0.0f); // A, W

			// Физические свойсва материала
			registerProperty(PropertyID::Friction, 0.2f);
			registerProperty(PropertyID::Restitution, 0.1f);

			registerSignal("touched", static_cast<SoRawSignal*>(&touched));
			registerSignal("untouched", static_cast<SoRawSignal*>(&untouched));
		}
		void addConstraint(Instance* c) {
			if (c->isA("Constraint")) {
				this->Constraints.push_back(c);
			}
		}
		void removeConstraint(Instance* c) {
			auto it = this->Constraints.begin();
			while (it != this->Constraints.end()) {
				if (*it == c) {
					this->Constraints.erase(it);
					break;
				} else {
					++it;
				}
			}
		}

		void addTouched(const PartTouchedInfo& p) {
			if (this->Touching.count(p.p2->InstanceID)) return;
			this->Touching.insert(p.p2->InstanceID);
			touched.fire(p.p2, p);
		}
		void removeTouched(Instance* p) {
			if (this->Touching.count(p->InstanceID)) {
				this->Touching.erase(p->InstanceID);
				untouched.fire(p);
			}
		}
		void removeDeadTouching(uint64_t iid) {
			this->Touching.erase(iid);
		}
};

class Part : public BasePart {
	public:
		Part() : BasePart() {
			//className = "Part";
			classNames.push_back("Part");
		}
};

class MeshPart : public BasePart, public UsingAssets {
	public:
#if defined(CLIENT)
		// Данная мапа врядли будет доступна скриптам
		// И она практически не используется сервером
		// Но если я доделаю динамические методы классов для сервера
		// ДЛя чего-то это и можно использовать

		//std::unordered_map<int, Instance*> InstancesByIndices;
		std::vector<Instance*> InstancesByIndices;
#endif

		MeshPart() : BasePart(), UsingAssets(this) {
			classNames.push_back("MeshPart");

			registerProperty(PropertyID::Asset, "");
			bindPropertyWithAsset(PropertyID::Asset, 1); // type 1 is a GLB Mesh

			registerProperty(PropertyID::CollisionShapeType, 0);
			// 0 - convex hull
			// 1 - mesh (static only / or anchored only)

			registerProperty(PropertyID::ForcePhysicsBodyToPrimitive, false);

			// Ставим значения по-умолчанию в единицу для лучшего импорта собственных моделей
			setProperty(PropertyID::Size, Vec3{1, 1, 1});
			//setProperty(PropertyID::Emissive,  1.0f); // emissive является глобальным ползунком
			//setProperty(PropertyID::Roughness, 1.0f); // roughness заменяется
			//setProperty(PropertyID::Metalness, 1.0f); // metalness заменяется
			
			//setProperty(PropertyID::Color, Color4{255, 255, 255, 255}); // цвет не управляется
			//setProperty(PropertyID::Specular,  1.0f); // specular не управляется

#if defined(CLIENT)
			// Сбор костей. Для рендеринга
			_onChildMoved.connect([this](Instance* i, const std::string& state) {
				// Я не доверяю state
				// У него есть три состояния: moved, created, removed
				// Когда-нибудь мне надо проверить достоверность работы состояния
				// а пока я вручную проверю, принадлежит ли этот объект мне

				if (i->isA("Bone")) {
					/*int indx = std::get<int>(i->getCorrectlyProperty(PropertyID::Indice));
					auto it = InstancesByIndices.find(indx);
					bool having = it != InstancesByIndices.end();

					if (isDescendantOf(i)) {
						//InstancesByIndices[i] = i;
						if (having)
							it->second = i;
						else
							InstancesByIndices.emplace(indx, i);
					} else {
						if (having && it->second == i) InstancesByIndices.erase(it);
					}*/

					int indx = std::get<int>(i->getCorrectlyProperty(PropertyID::Indice));
					if (indx >= 0 && indx >= InstancesByIndices.size()) {
						InstancesByIndices.resize(indx+1);
					}
					if (indx >= 0) InstancesByIndices[indx] = i;
				}
			});
			_onBeforePropertyChanged.connect([this](Instance* i, PropertyID type, const std::string& whoami) {
				// Событие вызывается ровно до смены свойства
				// Перменная i всегда будет лежать внутри этого, т.к. она вызывается рекурсивно к родителям
				if (!i->isA("Bone")) return;

				if (type == PropertyID::Indice) {
					int indx = std::get<int>(i->getCorrectlyProperty(PropertyID::Indice));
					
					/*auto it = InstancesByIndices.find(indx);
					if (it != InstancesByIndices.end() && it->second == i) {
						InstancesByIndices.erase(it); // На что сменится переменная, ещё неизвестно в рамках оптимизации производительности
					};*/

					if (indx >= 0) InstancesByIndices[indx] = nullptr;
					/*auto it = InstancesByIndices.end();
					while (it != InstancesByIndices.begin()) {
						it--;
						if (*it != nullptr) {
							InstancesByIndices.resize();
						}
					}*/

					auto it = std::find_if(InstancesByIndices.rbegin(), InstancesByIndices.rend(), [](const Instance* ptr) {
						return ptr != nullptr;
					});

					size_t size = std::distance(InstancesByIndices.begin(), it.base());

					InstancesByIndices.resize(size);
				}
			});
			_onPropertyChanged.connect([this](Instance* i, PropertyID type, const std::string& whoami) {
				// Событие вызывается после изменения
				if (!i->isA("Bone")) return;

				if (type == PropertyID::Indice) {
					// Вызов _onPropertyChangedBefore до этого всегда гарантирован, поэтому достаточно записать
					int indx = std::get<int>(i->getCorrectlyProperty(PropertyID::Indice));
					if (indx >= 0 && indx >= InstancesByIndices.size()) {
						InstancesByIndices.resize(indx+1);
					}

					if (indx >= 0) InstancesByIndices[indx] = i; 
				}
			});
#endif
		}
};