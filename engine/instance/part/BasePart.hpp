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

		// Свойства
		bool anchored = false;
		bool cancollide = true;
		Color4 color{0,0,0,255};
		Vec3 velocity{};
		Vec3 rotvelocity{};
		Vec3 angularfactor{1.0f, 1.0f, 1.0f};
		float mass = 1.0f;
		int shape = 0;

		// Визуальные свойства
		float emissive = 0.0f;
		float roughness = 0.0f;
		float specular = 0.0f;
		float metalness = 0.0f;

		// Физические
		float friction = 0.2f;
		float restitution = 0.1f;


		BasePart() : Transformable() {
			//className = "BasePart";
			classNames.push_back("BasePart");
			
			//registerProperty(PropertyID::CFrame, CFrame::zero(), PropertyData{ true, true });
			setProperty(PropertyID::Size, Vec3{10, 5, 2});

			registerProperty(PropertyID::Anchored, &BasePart::anchored);
			registerProperty(PropertyID::CanCollide, &BasePart::cancollide);
			registerProperty(PropertyID::Color, &BasePart::color);

			
			registerProperty(PropertyID::Velocity, &BasePart::velocity, PropertyData{ false, true });
			registerProperty(PropertyID::RotVelocity, &BasePart::rotvelocity, PropertyData{ false, true });
			registerProperty(PropertyID::AngularFactor, &BasePart::angularfactor);

			registerProperty(PropertyID::Mass, &BasePart::mass);
			registerProperty(PropertyID::Shape, &BasePart::shape);

			// Материал / Визуальные свойства материала
			registerProperty(PropertyID::Emissive,   &BasePart::emissive); // R, X
			registerProperty(PropertyID::Roughness, &BasePart::roughness); // G, Y
			registerProperty(PropertyID::Specular,   &BasePart::specular); // B, Z
			registerProperty(PropertyID::Metalness, &BasePart::metalness); // A, W

			// Физические свойсва материала
			registerProperty(PropertyID::Friction, &BasePart::friction);
			registerProperty(PropertyID::Restitution, &BasePart::restitution);


			auto& c = getPropertyData(PropertyID::CFrame);
			c.ownableByPlayer = true;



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
			setProperty<std::string>(PropertyID::Name, "Part");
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
		std::string asset = "";
		int collisionshapetype = 0;
		bool forcephysicsbodytoprimitive = false;

		MeshPart() : BasePart(), UsingAssets(this) {
			classNames.push_back("MeshPart");
			setProperty<std::string>(PropertyID::Name, "MeshPart");

			registerProperty(PropertyID::Asset, &MeshPart::asset);
			bindPropertyWithAsset(PropertyID::Asset, 1); // type 1 is a GLB Mesh

			registerProperty(PropertyID::CollisionShapeType, &MeshPart::collisionshapetype);
			// 0 - convex hull
			// 1 - mesh (static only / or anchored only)

			registerProperty(PropertyID::ForcePhysicsBodyToPrimitive, &MeshPart::forcephysicsbodytoprimitive);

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

				if (i->isA("SkinningBone")) {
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

					int indx = *i->getProperty<int>(PropertyID::Indice);
					if (indx >= 0 && indx >= InstancesByIndices.size()) {
						InstancesByIndices.resize(indx+1);
					}
					if (indx >= 0) InstancesByIndices[indx] = i;
				}
			});
			_onBeforePropertyChanged.connect([this](Instance* i, PropertyID type, const std::string& whoami) {
				// Событие вызывается ровно до смены свойства
				// Перменная i всегда будет лежать внутри этого, т.к. она вызывается рекурсивно к родителям
				if (!i->isA("SkinningBone")) return;

				if (type == PropertyID::Indice) {
					int indx = *i->getProperty<int>(PropertyID::Indice);
					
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
				if (!i->isA("SkinningBone")) return;

				if (type == PropertyID::Indice) {
					// Вызов _onPropertyChangedBefore до этого всегда гарантирован, поэтому достаточно записать
					int indx = *i->getProperty<int>(PropertyID::Indice);
					if (indx >= 0 && indx >= InstancesByIndices.size()) {
						InstancesByIndices.resize(indx+1);
					}

					if (indx >= 0) InstancesByIndices[indx] = i; 
				}
			});
#endif
		}
};