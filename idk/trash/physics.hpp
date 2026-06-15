#pragma once

#include <string>
#include <unordered_map>
#include <btBulletDynamicsCommon.h>
#include <BulletCollision/GImpact/btGImpactShape.h>
#include <BulletCollision/GImpact/btGImpactCollisionAlgorithm.h>
#include <iostream>

#include "some.hpp"

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
//#include "tiny_gltf.h"

#include "../instance/Instance.hpp"
#include "../instance/assetmanager/assetmanager.hpp"
#include "../instance/constraint/Weld.hpp"
#include "../instance/part/BasePart.hpp"
#include "../structures/coords.hpp"

#include "../packets.hpp"

float meters2my = 1.0f;//10.0f;

class mpbtWorld : public btDiscreteDynamicsWorld {
    public:
        Instance* whoami = nullptr;
        std::unordered_map<Instance*, btRigidBody*> BodyByInstance;
        std::unordered_map<Instance*, btFixedConstraint*> WeldByInstance;
        std::unordered_map<std::string, btCollisionShape*> CollisionShapesByMipuAsset;

        // Поля теперь просто указатели
        btDefaultCollisionConfiguration* m_config;
        btCollisionDispatcher* m_dispatcher;
        btBroadphaseInterface* m_broadphase;
        btSequentialImpulseConstraintSolver* m_solver;

        // Используем вспомогательный конструктор, чтобы сначала создать части, а потом мир
        mpbtWorld(
            btDefaultCollisionConfiguration* config,
            btCollisionDispatcher* dispatcher,
            btBroadphaseInterface* broadphase,
            btSequentialImpulseConstraintSolver* solver
        ) : btDiscreteDynamicsWorld(dispatcher, broadphase, solver, config),
            m_config(config), m_dispatcher(dispatcher), 
            m_broadphase(broadphase), m_solver(solver) 
        {
            //btGImpactCollisionAlgorithm::registerAlgorithm(dispatcher);

            this->setGravity(btVector3(0.0f, -9.81f, 0.0f));
        }

        static mpbtWorld* Create() {
            auto config = new btDefaultCollisionConfiguration();
            auto dispatcher = new btCollisionDispatcher(config);
            auto broadphase = new btDbvtBroadphase();
            auto solver = new btSequentialImpulseConstraintSolver();
        
            return new mpbtWorld(config, dispatcher, broadphase, solver);
        }

        void mpSetGravity(Vec3 v) {
            // В Bullet по стандарту все координаты определяются в метрах
            this->setGravity(btVector3(v.x, v.y, v.z));
        }

        bool mpHas(Instance* i) {
            return this->BodyByInstance.count(i) > 0 || this->WeldByInstance.count(i) > 0;
        }

        void mpCreatePhysicsBody(Instance* part) {
            Vec3 size = std::get<Vec3>(part->getCorrectlyProperty("Size"));
            CFrame cf = std::get<CFrame>(part->getCorrectlyProperty("CFrame"));
            float Mass = std::get<float>(part->getCorrectlyProperty("Mass"));
            bool anchored = std::get<bool>(part->getCorrectlyProperty("Anchored"));
            Vec3 vel = std::get<Vec3>(part->getCorrectlyProperty("Velocity"));
            Vec3 rotvel = std::get<Vec3>(part->getCorrectlyProperty("RotVelocity"));
            int PrimitiveType = std::get<int>(part->getCorrectlyProperty("Shape"));
            Vec3 af = std::get<Vec3>(part->getCorrectlyProperty("AngularFactor")); 

            bool ForcePhysicsBodyToPrimitive = false;
            std::string meshAsset = ""; // Тут логика получения имени ассета из твоего Instance
            if (part->isA("MeshPart")) {
                meshAsset = std::get<std::string>(
                    part->getCorrectlyProperty("Asset")
                );
                ForcePhysicsBodyToPrimitive = std::get<bool>(part->getCorrectlyProperty("ForcePhysicsBodyToPrimitive"));
            }

            btCollisionShape* shape = nullptr;
            if (!meshAsset.empty() && CollisionShapesByMipuAsset.count(meshAsset) && !ForcePhysicsBodyToPrimitive) {
                btVector3 scale(size.x / 2 / meters2my, size.y / 2 / meters2my, size.z / 2 / meters2my);

                /*btGImpactMeshShape* baseGImpact = static_cast<btGImpactMeshShape*>(CollisionShapesByMipuAsset[meshAsset]);
                btGImpactMeshShape* _shape = new btGImpactMeshShape(*baseGImpact);
                _shape->setLocalScaling(scale);
                _shape->updateBound();
                shape = _shape;*/
                btConvexHullShape* b = static_cast<btConvexHullShape*>(CollisionShapesByMipuAsset[meshAsset]);
                btConvexHullShape* _shape = new btConvexHullShape(*b);
                _shape->setLocalScaling(scale);
                shape = _shape;
            } else {
                // Дефолтная коробка
                shape = mpBtPrimitive(PrimitiveType, btVector3(
                    size.x / meters2my, size.y / meters2my, size.z / meters2my
                ));
                /*new btBoxShape(btVector3(
                    (size.x / meters2my) / 2.0f,
                    (size.y / meters2my) / 2.0f,
                    (size.z / meters2my) / 2.0f
                ));*/
            }

            bool isNotOwned = part->getOwner() != this->whoami;
            float mass = (anchored || isNotOwned) ? 0.0f : Mass;

            btVector3 localInertia(0, 0, 0);
            if (mass > 0) shape->calculateLocalInertia(mass, localInertia);

            btTransform transform;
            transform.setIdentity();
            transform.setOrigin(
                btVector3(
                    cf.position.x / meters2my,
                    cf.position.y / meters2my,
                    cf.position.z / meters2my
                )
            );

            // Конвертация твоих углов (в градусах) в кватернион Bullet
            btQuaternion quat;
            // ВНИМАНИЕ: Bullet использует радианы. 
            // Порядок в setEuler обычно YXZ (Yaw, Pitch, Roll) для игровых движков
            quat.setEuler(
                cf.rotation.yaw   * deg2rad, 
                cf.rotation.pitch * deg2rad, 
                cf.rotation.roll  * deg2rad
            );
            transform.setRotation(quat);

            btDefaultMotionState* motionState = new btDefaultMotionState(transform);

            btRigidBody::btRigidBodyConstructionInfo rbInfo(mass, motionState, shape, localInertia);
            btRigidBody* body = new btRigidBody(rbInfo);

            if (anchored || isNotOwned) {
                body->setCollisionFlags(body->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT);
                //body->setActivationState(DISABLE_DEACTIVATION);
            }
            
            body->setAngularFactor(btVector3(
                af.x,
                af.y,
                af.z
            ));
            body->setLinearVelocity(
                btVector3(
                    vel.x,
                    vel.y,
                    vel.z
                )
            );
            body->setAngularVelocity(
                btVector3(
                    rotvel.x,
                    rotvel.y,
                    rotvel.z
                )
            );

            BodyByInstance[part] = body;

            body->setUserPointer(part);
            this->addRigidBody(body);
            if (mass > 0) {
                body->activate(true);
                body->setDamping(0.1f, 0.1f);
            }
        }

        void mpUpdate() {
            for (int i = this->getNumCollisionObjects() - 1; i >= 0; i--) {
                btCollisionObject* obj;
                btRigidBody* body;
                try {
                    obj = this->getCollisionObjectArray()[i];
                    if (!obj) continue;
                    body = btRigidBody::upcast(obj);
                    if (!body) continue;
                } catch(...) { continue; }
                if (body && body->getMotionState()) {
                    if (body->isActive()) {
                        // Достаем наш Instance
                        Instance* part = static_cast<Instance*>(body->getUserPointer());
                        if (part->getOwner() != whoami) continue;

                        btTransform trans;
                        body->getMotionState()->getWorldTransform(trans);

                        // Обновляем CFrame парта (клиенты получат обновление через dirtyProperties)
                        CFrame newCf;
                        newCf.position = { 
                            trans.getOrigin().getX() * meters2my,
                            trans.getOrigin().getY() * meters2my,
                            trans.getOrigin().getZ() * meters2my
                        };
                        //std::cout << "Bullet Pos: " << trans.getOrigin().getY() << std::endl;
                        // Тут также обновляем rotation...

                        btQuaternion btQuat = trans.getRotation();
                        // Нам нужно вытащить углы обратно. У Bullet есть метод getEulerZYX или подобные, 
                        // но проще всего вытащить через вспомогательные переменные:
                        btScalar pitch, yaw, roll; // xyz
                        btQuat.getEulerZYX(roll, yaw, pitch); // Порядок зависит от того, как ты его задавал


                        // КОРОЧЕ
                        // Чат-ассистент сошел сума и уже несколько недель не может исрпаивтьэ
                        // баг с этими углами. Я еле сам починил, решив посмотреть, в каком они вообще порядке
                        // >-<


                        newCf.rotation = { 
                            pitch * rad2deg, 
                            yaw   * rad2deg, 
                            roll  * rad2deg 
                        };

                        part->setProperty("CFrame", newCf, true, false, "phystick");
                        //std::cout << newCf.toString() << std::endl;

                        // И не забываем про Velocity для твоих новых свойств!
                        btVector3 vel = body->getLinearVelocity();
                        part->setProperty("Velocity", Vec3{vel.x() * meters2my, vel.y() * meters2my, vel.z() * meters2my}, true, false, "phystick");

                        btVector3 rotvel = body->getAngularVelocity();
                        part->setProperty("RotVelocity", Vec3{rotvel.x() * meters2my, rotvel.y() * meters2my, rotvel.z() * meters2my}, true, false, "phystick");
                    }
                }
            }
        }
        void mpSimulationAndUpdate(float deltaTime) {
            this->stepSimulation(deltaTime, 10, 1.0f / 60.0f);
            this->mpUpdate();
        }

        void mpOnOwnerOrAnchoredOrMassChanged(Instance* i) {
            if (!BodyByInstance.count(i)) return;
            btRigidBody* body = BodyByInstance[i];

            // 1. Определяем, должен ли объект быть статичным (масса 0 в Bullet)
            bool isAnchored = std::get<bool>(i->getCorrectlyProperty("Anchored"));
            bool isExternalOwner = (i->getOwner() != this->whoami);
    
            float newMass = (isAnchored || isExternalOwner) ? 0.0f : std::get<float>(i->getCorrectlyProperty("Mass"));

            auto flags = body->getCollisionFlags();
            bool havingKinematicBodyFlag = (flags & btCollisionObject::CF_KINEMATIC_OBJECT) != 0;

            if ((isAnchored || isExternalOwner) && !havingKinematicBodyFlag) {
                body->setCollisionFlags(flags | btCollisionObject::CF_KINEMATIC_OBJECT);
                //body->setActivationState(DISABLE_DEACTIVATION);
            }
            if (!(isAnchored || isExternalOwner) && havingKinematicBodyFlag) {
                body->setCollisionFlags(flags & ~btCollisionObject::CF_KINEMATIC_OBJECT);
                //body->setActivationState(ACTIVE_TAG);
            }

            // 2. Рассчитываем инерцию на основе СУЩЕСТВУЮЩЕЙ формы
            btVector3 localInertia(0, 0, 0);
            if (newMass > 0.0f) {
                body->getCollisionShape()->calculateLocalInertia(newMass, localInertia);
            }

            // 3. Применяем изменения к телу
            body->setMassProps(newMass, localInertia);
            body->updateInertiaTensor(); // Важно для корректного вращения

            // 4. Если объект перестал быть Anchored, его нужно "разбудить"
            body->activate(true);
        }

        void mpUpdateWeld(Instance* weld) {
            if (WeldByInstance.count(weld)) {
                btFixedConstraint* a = WeldByInstance[weld];
                this->removeConstraint(a);
                WeldByInstance.erase(weld);
                delete a;
            }

            //std::cout << "Updating Weld :b" << std::endl;

            Weld* w = static_cast<Weld*>(weld);
            BasePart* part0 = w->getPart0();
            BasePart* part1 = w->getPart1();

            if (part0 == nullptr || part1 == nullptr) {
                //std::cout << "Not has part0 or part1 :<" << std::endl;
                return;
            }
            if (!this->mpHas(part0) || !this->mpHas(part1)) {
                //std::cout << "Not including part0 or part1 :<" << std::endl;
                return;
            }

            btRigidBody* bodyA = this->BodyByInstance[part0];
            btRigidBody* bodyB = this->BodyByInstance[part1];

            // Достаем трансформации из тел Bullet
            btTransform transA = bodyA->getWorldTransform();
            btTransform transB = bodyB->getWorldTransform();

            // frameInA — это положение B в пространстве A
            btTransform frameInA = transA.inverse() * transB;
            btTransform frameInB = btTransform::getIdentity();

            btFixedConstraint* fixed = new btFixedConstraint(*bodyA, *bodyB, frameInA, frameInB);
            WeldByInstance[weld] = fixed;
            this->addConstraint(fixed, true);
        }

        // Вспомогательный метод для создания/обновления формы
        void mpRefreshCollisionShape(Instance* part) {
            if (!BodyByInstance.count(part)) return;
    
            btRigidBody* body = BodyByInstance[part];
            Vec3 size = std::get<Vec3>(part->getCorrectlyProperty("Size"));
            int PrimitiveType = std::get<int>(part->getCorrectlyProperty("Shape"));

            bool ForcePhysicsBodyToPrimitive = false;
    
            btCollisionShape* oldShape = body->getCollisionShape();
            btCollisionShape* newShape = nullptr;

            std::string meshAsset = "";
            if (part->isA("MeshPart")) {
                meshAsset = std::get<std::string>(part->getCorrectlyProperty("Asset"));
                ForcePhysicsBodyToPrimitive = std::get<bool>(part->getCorrectlyProperty("ForcePhysicsBodyToPrimitive"));
            }

            if (!meshAsset.empty() && CollisionShapesByMipuAsset.count(meshAsset) && !ForcePhysicsBodyToPrimitive) {
                btVector3 scale(size.x / 2 / meters2my, size.y / 2 / meters2my, size.z / 2 / meters2my);

                
                btConvexHullShape* b = static_cast<btConvexHullShape*>(CollisionShapesByMipuAsset[meshAsset]);
                btConvexHullShape* _shape = new btConvexHullShape(*b);
                _shape->setLocalScaling(scale);
                newShape = _shape;
                //newShape->updateBound();
            } else {
                // Дефолтный бокс (делим на 2, так как Bullet берет half-extents)
                /*newShape = new btBoxShape(btVector3(
                    (size.x / meters2my) / 2.0f,
                    (size.y / meters2my) / 2.0f,
                    (size.z / meters2my) / 2.0f
                ));*/
                newShape = mpBtPrimitive(PrimitiveType, btVector3(
                    size.x / meters2my, size.y / meters2my, size.z / meters2my
                ));
            }

            // Заменяем форму в теле
            body->setCollisionShape(newShape);
    
            // Пересчитываем инерцию, если объект динамический
            float mass = body->getInvMass() > 0 ? 1.0f / body->getInvMass() : 0.0f;
            if (mass > 0) {
                btVector3 inertia(0, 0, 0);
                newShape->calculateLocalInertia(mass, inertia);
                body->setMassProps(mass, inertia);
            }

            // Удаляем СТАРУЮ форму (но только если это не базовый ассет!)
            // В mpRemoveInstance ты уже это делаешь, здесь тоже нужно
            if (oldShape) delete oldShape; 
        }

        void mpOnPropertyChange(Instance* part, PropertyID key, const std::string& calledby) {
            if (calledby == "phystick") return;

            // ДЛЯ BASEPART
            if (BodyByInstance.count(part) < 1) return;

            btRigidBody* body = BodyByInstance[part];
            bool imOwn = part->getOwner() == this->whoami;

            if (key == PropertyID::CFrame) {
                CFrame cf = std::get<CFrame>(part->getCorrectlyProperty(key));
                
                btTransform transform;
                transform.setIdentity();
                transform.setOrigin(
                    btVector3(
                        cf.position.x / meters2my, 
                        cf.position.y / meters2my, 
                        cf.position.z / meters2my
                    )
                );

                btQuaternion quat;

                quat.setEuler(
                    cf.rotation.yaw   * deg2rad, 
                    cf.rotation.pitch * deg2rad, 
                    cf.rotation.roll  * deg2rad
                );
                transform.setRotation(quat);

                //body->setMotionState(btMotionState(transform));
                body->setWorldTransform(transform);
                body->getMotionState()->setWorldTransform(transform);
                body->activate(true);
            }
            if (key == PropertyID::Size || key == PropertyID::Asset || key == PropertyID::ForcePhysicsBodyToPrimitive || key == PropertyID::Shape) {
                this->mpRefreshCollisionShape(part);
            }
            
            //if (!imOwn) return;

            if (key == PropertyID::AngularFactor) {
                Vec3 af = std::get<Vec3>(part->getCorrectlyProperty("AngularFactor"));
                body->setAngularFactor(btVector3(
                    af.x,
                    af.y,
                    af.z
                ));
            }

            if (key == PropertyID::Velocity) {
                Vec3 vel = std::get<Vec3>(part->getCorrectlyProperty(key));
                body->setLinearVelocity(
                    btVector3(
                        vel.x,
                        vel.y,
                        vel.z
                    )
                );
                body->activate(true);
            }
            if (key == PropertyID::RotVelocity) {
                Vec3 rotvel = std::get<Vec3>(part->getCorrectlyProperty(key));
                body->setAngularVelocity(
                    btVector3(
                        rotvel.x,
                        rotvel.y,
                        rotvel.z
                    )
                );
                body->activate(true);
            }
            if (key == PropertyID::Anchored || key == PropertyID::Mass) {
                this->mpOnOwnerOrAnchoredOrMassChanged(part);
            }
        }

        void onAssetUse(const std::string& name, const RawAsset* asset, bool usingd) {
            if (usingd) {
                if (asset->type == AssetType::Mesh) {
                    if (CollisionShapesByMipuAsset.count(name)) return;
                    std::cout << "[System] Trying to import Mesh as CollisionShape" << std::endl;
                    try {
                        CollisionShapesByMipuAsset[name] = createCollisionConvexHullShapeFromGltfBuffer(asset->data);

                        // ОБНОВЛЯЕМ ВСЕ ОБЪЕКТЫ, КОТОРЫЕ ИСПОЛЬЗУЮТ ЭТОТ АССЕТ
                        for (auto const& [part, body] : BodyByInstance) {
                            if (part->isA("MeshPart")) {
                                std::string currentAsset = std::get<std::string>(part->getCorrectlyProperty("Asset"));
                                if (currentAsset == name) {
                                    mpRefreshCollisionShape(part);
                                }
                            }
                        }
                    } catch(...) {};
                }
            } else {
                if (asset->type == AssetType::Mesh) {
                    // Удаляем вручную т.к. Bullet сам за себя это не делает
                    if (CollisionShapesByMipuAsset.count(name)) {
                        auto* a = CollisionShapesByMipuAsset.at(name);
                        CollisionShapesByMipuAsset.erase(name);
                        delete a;
                    }
                }

                if (asset->type == AssetType::Mesh) {
                    if (CollisionShapesByMipuAsset.count(name)) {
                        btCollisionShape* baseShape = CollisionShapesByMipuAsset[name];

                        // 1. Сначала проходим по всем телам в мире
                        for (auto const& [part, body] : BodyByInstance) {
                            if (part->isA("MeshPart")) {
                                std::string currentAsset = std::get<std::string>(part->getCorrectlyProperty("Asset"));
                                if (currentAsset == name) {
                                    // Переключаем объект на обычный бокс, чтобы он не ссылался на удаляемый меш
                                    // (Метод mpRefreshCollisionShape создаст бокс, если не найдет ассет в мапе)
                                    mpRefreshCollisionShape(part);
                                }
                            }
                        }

                        // 2. Теперь, когда ни одно тело не ссылается на baseShape, удаляем его
                        CollisionShapesByMipuAsset.erase(name);

                        if (baseShape->getShapeType() == TRIANGLE_MESH_SHAPE_PROXYTYPE) {
                            auto* meshShape = static_cast<btBvhTriangleMeshShape*>(baseShape);
                            btStridingMeshInterface* meshInterface = meshShape->getMeshInterface();
            
                            // Удаляем интерфейс (тот самый btTriangleMesh, что мы создали через new)
                            delete meshInterface;
                        }

                        delete baseShape;
            
                        // ПРИМЕЧАНИЕ: Если внутри createCollisionShapeFromGltfBuffer 
                        // ты создавал btTriangleMesh через new, его тоже нужно удалить!
                    
                        // Хорошо, я нашел, вроде это оно
                    }
                }
            }
        }

        void applyImpulseToBody(Instance* part, Vec3 p) {
            if (!BodyByInstance.count(part)) return;
            btRigidBody* body = BodyByInstance[part];

            //btVector3 targetVel = btVector3(p.x, p.y, p.z);
            btVector3 currentVel = body->getLinearVelocity();

            float dx = p.x - currentVel.getX();
            float dz = p.z - currentVel.getZ();
    
            // Для Y логика особая: если p.y == 0, мы НЕ должны мешать гравитации падать!
            float dy = 0.0f;
            if (p.y > 0.001f) {
                // Это прыжок. Игнорируем текущую вертикальную скорость, чтобы прыгнуть четко вверх
                dy = p.y - currentVel.getY(); 
            }

            //btVector3 velocityDiff = targetVel - currentVel;
            //velocityDiff.setY(0);

            body->applyCentralImpulse(btVector3(
                dx * body->getMass() * 0.1f,
                dy * body->getMass(),
                dz * body->getMass() * 0.1f
            ));
            
            if (p.x != 0 || p.y != 0 || p.z != 0) {
                body->activate(true);
            }
        }

        void mpRemoveInstance(Instance* part) {
            if (part->isA("BasePart") && BodyByInstance.count(part)) {
                btRigidBody* body = BodyByInstance[part];
                BodyByInstance.erase(part);
                this->removeRigidBody(body);
                btMotionState* ms = body->getMotionState();
                btCollisionShape* sh = body->getCollisionShape();
                delete body;
                delete ms;
                delete sh;
            }
            if (part->isA("Weld") && WeldByInstance.count(part)) {
                btFixedConstraint* a = WeldByInstance[part];
                WeldByInstance.erase(part);
                this->removeConstraint(a);
                delete a;
            }
        }

        ~mpbtWorld() {
            for (auto const& [p, b] : BodyByInstance) {
                mpRemoveInstance(p);
            }
            for (auto const& [p, b] : WeldByInstance) {
                mpRemoveInstance(p);
            }
            for (auto const& [n, m] : CollisionShapesByMipuAsset) {
                RawAsset rw = RawAsset{ AssetType::Mesh, {} };
                onAssetUse(
                    n,
                    &rw, // Подделываем RawAsset
                    false
                );
            }
            delete m_solver;
            delete m_broadphase;
            delete m_dispatcher;
            delete m_config;
        }
};