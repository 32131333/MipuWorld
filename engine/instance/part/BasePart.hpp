#pragma once

#include "../Instance.hpp"
#include "../Transformable/Transformable.hpp"
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_set>

#include "../skinning/SkinningBone.hpp"
#include "../skinning/Morph.hpp"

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

class MeshPart : public BasePart {
	public:
		// Данная мапа врядли будет доступна скриптам
		// И она практически не используется сервером
		// Но если я доделаю динамические методы классов для сервера
		// ДЛя чего-то это и можно использовать

		//std::unordered_map<int, Instance*> InstancesByIndices;
		std::vector<Instance*> InstancesByIndices;
		std::vector<glm::mat4> skinningLocalTransformByIndices;
		std::vector<float> morphByIndex;
		std::vector<Instance*> morphInstanceByIndex;


		std::string asset = "";
		MipuWorldAssetManager::Asset* mdl = nullptr;
		int collisionshapetype = 0;
		bool forcephysicsbodytoprimitive = false;

		MeshPart() : BasePart() {
			classNames.push_back("MeshPart");
			setProperty<std::string>(PropertyID::Name, "MeshPart");

			registerProperty(PropertyID::Asset, &MeshPart::asset);
			bindPropertyWithAsset(PropertyID::Asset, &MeshPart::mdl); // type 1 is a GLB Mesh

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
			_onChildMoved.connect([this](Instance* i, const InstanceMoveType& state) {
				// Я не доверяю state
				// У него есть три состояния: moved, created, removed
				// Когда-нибудь мне надо проверить достоверность работы состояния
				// а пока я вручную проверю, принадлежит ли этот объект мне
				Instance* rawThis = static_cast<Instance*>(this);

				if (i->isA("SkinningBone")) {
					SkinningBone* b = static_cast<SkinningBone*>(i);
					bool isd = this->isAncestorOf(b);
					const int& indx = b->indice;
					if (b->_bindedWith != nullptr && b->_bindedWith != rawThis) return;

					if (isd && b->_bindedWith != rawThis) {
						if (indx >= 0 && indx >= InstancesByIndices.size()) {
							InstancesByIndices.resize(indx+1);
							skinningLocalTransformByIndices.resize(indx+1, glm::mat4(1.0f));
						}
						if (indx >= 0) {
							if (InstancesByIndices[indx] != nullptr) {
								auto* a = static_cast<SkinningBone*>(InstancesByIndices[indx]);
								a->_bindedWith = nullptr;
							}

							b->_bindedWith = rawThis;
							InstancesByIndices[indx] = i;

							skinningLocalTransformByIndices[indx] = b->getMatrix();
						}
					} else if (!isd && b->_bindedWith == rawThis) {
						if (indx >= 0 && InstancesByIndices.size() > indx) {
							InstancesByIndices[indx] = nullptr;
							skinningLocalTransformByIndices[indx] = glm::mat4(1.0f);
						}

						auto it = std::find_if(InstancesByIndices.rbegin(), InstancesByIndices.rend(), [](const Instance* ptr) {
							return ptr != nullptr;
						});

						size_t size = std::distance(InstancesByIndices.begin(), it.base());

						InstancesByIndices.resize(size);
						skinningLocalTransformByIndices.resize(size);
					}
				} else if (i->isA("Morph")) {
					Morph* m = static_cast<Morph*>(i);
					bool isd = this->isAncestorOf(i);
					//morphByIndex
					if (m->_bindedWith != nullptr && m->_bindedWith != rawThis) return;
					
					if (isd && m->_bindedWith != rawThis) {
						const int& indx = m->index;
						if (indx >= 0 && indx >= morphInstanceByIndex.size()) {
							morphByIndex.resize(indx+1, 0.0f);
							morphInstanceByIndex.resize(indx+1);
						}
						if (indx >= 0) {
							if (morphInstanceByIndex[indx] != nullptr) {
								auto* a = static_cast<Morph*>(morphInstanceByIndex[indx]);
								a->_bindedWith = nullptr;
							}
							
							m->_bindedWith = rawThis;
							morphInstanceByIndex[indx] = i;

							morphByIndex[indx] = m->value;
						}
					} else if (!isd && m->_bindedWith == rawThis) {
						const int& indx = m->index;

						if (indx >= 0 && morphInstanceByIndex.size() > indx) {
							morphInstanceByIndex[indx] = nullptr;
							morphByIndex[indx] = 0.0f;
						}

						auto it = std::find_if(morphInstanceByIndex.rbegin(), morphInstanceByIndex.rend(), [](const Instance* ptr) {
							return ptr != nullptr;
						});

						size_t size = std::distance(morphInstanceByIndex.begin(), it.base());

						morphInstanceByIndex.resize(size);
						morphByIndex.resize(size);
					}
				}
			});
			_onBeforePropertyChanged.connect([this](Instance* i, PropertyID type, const std::string& whoami) {
				Instance* rawThis = static_cast<Instance*>(this);
				// Событие вызывается ровно до смены свойства
				// Перменная i всегда будет лежать внутри self, т.к. она вызывается рекурсивно к родителям

				if (i->isA("SkinningBone")) {
					SkinningBone* b = static_cast<SkinningBone*>(i);
					if (b->_bindedWith != rawThis) return;
					if (type == PropertyID::Indice) {
						const int& indx = b->indice;

						if (indx >= 0 && InstancesByIndices.size() > indx) {
							InstancesByIndices[indx] = nullptr;
							skinningLocalTransformByIndices[indx] = glm::mat4(1.0f);
						}

						auto it = std::find_if(InstancesByIndices.rbegin(), InstancesByIndices.rend(), [](const Instance* ptr) {
							return ptr != nullptr;
						});

						size_t size = std::distance(InstancesByIndices.begin(), it.base());

						InstancesByIndices.resize(size);
						skinningLocalTransformByIndices.resize(size);
					}
				} else if (i->isA("Morph")) {
					Morph* m = static_cast<Morph*>(i);
					if (m->_bindedWith != rawThis) return;
					if (type == PropertyID::Index) {
						const int& indx = m->index;

						if (indx >= 0 && morphInstanceByIndex.size() > indx) {
							morphInstanceByIndex[indx] = nullptr;
							morphByIndex[indx] = 0.0f;
						}

						auto it = std::find_if(morphInstanceByIndex.rbegin(), morphInstanceByIndex.rend(), [](const Instance* ptr) {
							return ptr != nullptr;
						});

						size_t size = std::distance(morphInstanceByIndex.begin(), it.base());

						morphInstanceByIndex.resize(size);
						morphByIndex.resize(size);
					}
				}
			});
			_onPropertyChanged.connect([this](Instance* i, PropertyID type, const std::string& whoami) {
				Instance* rawThis = static_cast<Instance*>(this);
				// Событие вызывается после изменения
				if (i->isA("SkinningBone")) {
					SkinningBone* b = static_cast<SkinningBone*>(i);
					const int& indx = b->indice;

					if (b->_bindedWith != nullptr && b->_bindedWith != rawThis) return;

					if (type == PropertyID::Indice) {
						// Вызов _onPropertyChangedBefore до этого всегда гарантирован, поэтому достаточно записать
		
	 				  	if (indx >= 0 && indx >= InstancesByIndices.size()) {
							InstancesByIndices.resize(indx+1);
							skinningLocalTransformByIndices.resize(indx+1, glm::mat4(1.0f));
						} else if (indx >= 0) {
							if (InstancesByIndices[indx] != nullptr) {
								auto* a = static_cast<SkinningBone*>(InstancesByIndices[indx]);
								a->_bindedWith = nullptr;
							}
						}

						if (indx >= 0) {
							InstancesByIndices[indx] = i;
							skinningLocalTransformByIndices[indx] = b->getMatrix();
							b->_bindedWith = rawThis;
						} else {
							b->_bindedWith = nullptr;
						}

					} else if (type == PropertyID::CFrame || type == PropertyID::Size) {
						if (b->_bindedWith == rawThis && indx >= 0 && indx < skinningLocalTransformByIndices.size()) {
							skinningLocalTransformByIndices[indx] = b->getMatrix();
						}
					}
				} else if (i->isA("Morph")) {
					Morph* m = static_cast<Morph*>(i);

					const int& indx = m->index;

					if (m->_bindedWith != nullptr && m->_bindedWith != rawThis) return;

					if (type == PropertyID::Index) {
						// Вызов _onPropertyChangedBefore до этого всегда гарантирован, поэтому достаточно записать
		
	 				  	if (indx >= 0 && indx >= morphInstanceByIndex.size()) {
							morphInstanceByIndex.resize(indx+1);
							morphByIndex.resize(indx+1, 0.0f);
						} else if (indx >= 0) {
							if (morphInstanceByIndex[indx] != nullptr) {
								auto* a = static_cast<Morph*>(morphInstanceByIndex[indx]);
								a->_bindedWith = nullptr;
							}
						}

						if (indx >= 0) {
							morphInstanceByIndex[indx] = i;
							morphByIndex[indx] = m->value;
							m->_bindedWith = rawThis;
						} else {
							m->_bindedWith = nullptr;
						}

					} else if (type == PropertyID::Value) {
						if (m->_bindedWith == rawThis && indx >= 0 && indx < morphByIndex.size()) {
							morphByIndex[indx] = m->value;
						}
					}
				}
			});



			onRemove.connect([this](std::vector<Instance*>& a) {
				Instance* rawThis = static_cast<Instance*>(this);
				for (auto* d : a) {
					if (d->isA("SkinningBone")) {
						SkinningBone* b = static_cast<SkinningBone*>(d);
						const int& indx = b->indice;
					
						if (b->_bindedWith == rawThis) {
							if (indx >= 0 && InstancesByIndices.size() > indx) {
								InstancesByIndices[indx] = nullptr;
								skinningLocalTransformByIndices[indx] = glm::mat4(1.0f);
							}

							auto it = std::find_if(InstancesByIndices.rbegin(), InstancesByIndices.rend(), [](const Instance* ptr) {
								return ptr != nullptr;
							});

							size_t size = std::distance(InstancesByIndices.begin(), it.base());

							InstancesByIndices.resize(size);
							skinningLocalTransformByIndices.resize(size);

							b->_bindedWith = nullptr;
						}
					} else if (d->isA("Morph")) {
						Morph* m = static_cast<Morph*>(d);

						if (m->_bindedWith == rawThis) {
							const int& indx = m->index;

							if (indx >= 0 && morphInstanceByIndex.size() > indx) {
								morphInstanceByIndex[indx] = nullptr;
								morphByIndex[indx] = 0.0f;
							}

							auto it = std::find_if(morphInstanceByIndex.rbegin(), morphInstanceByIndex.rend(), [](const Instance* ptr) {
								return ptr != nullptr;
							});

							size_t size = std::distance(morphInstanceByIndex.begin(), it.base());

							morphInstanceByIndex.resize(size);
							morphByIndex.resize(size);

							m->_bindedWith = nullptr;
						}
					}
				}
			});
#endif
		}
};