#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>

#include <unordered_map>
#include <string>
#include <thread>
#include <iostream>
#include <stdexcept>
#include <queue>
#include <mutex>

#include "../instance/Instance.hpp"
#include "../instance/assetmanager/assetmanager.hpp"
#include "../instance/constraint/Weld.hpp"
#include "../instance/part/BasePart.hpp"
#include "../structures/coords.hpp"
#include "../packets.hpp"
#include "jsome.hpp"

float meters2my = 1.0f;

namespace JPH {
    #ifdef JPH_DISABLE_ASSERTS
        // Сигнатура типа AssertFailedFunction из недр Jolt
        bool (*AssertFailed)(const char* inExpression, const char* inMessage, const char* inFile, uint inLine) = nullptr;
    #endif
}

bool JoltInitialized = false;
void initialiseJolt() {
    std::cout << "[System] Initializing Jolt" << std::endl;
    if (JoltInitialized) return;
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();
    JoltInitialized = true;
    std::cout << "[System] Initialized Jolt. THX THX THX THX U MY SYSTEM :3333" << std::endl;
}


namespace Layers {
    static constexpr JPH::ObjectLayer NON_MOVING = 0;
    static constexpr JPH::ObjectLayer MOVING = 1;
    static constexpr JPH::uint NUM_LAYERS = 2;
}

namespace BroadPhaseLayers {
    static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
    static constexpr JPH::BroadPhaseLayer MOVING(1);
    static constexpr JPH::uint NUM_LAYERS = 2;
}

class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
public:
    BPLayerInterfaceImpl() {
        mObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
        mObjectToBroadPhase[Layers::MOVING] = BroadPhaseLayers::MOVING;
    }
    virtual JPH::uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }
    virtual JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override { return mObjectToBroadPhase[inLayer]; }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    virtual const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override {
        if (inLayer == BroadPhaseLayers::NON_MOVING) return "NON_MOVING";
        if (inLayer == BroadPhaseLayers::MOVING) return "MOVING";
        return "INVALID";
    }
#endif
private:
    JPH::BroadPhaseLayer mObjectToBroadPhase[Layers::NUM_LAYERS];
};

class ObjectVsBroadPhaseLayerFilterImpl final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    virtual bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override {
        if (inLayer1 == Layers::NON_MOVING) return inLayer2 == BroadPhaseLayers::MOVING;
        return true;
    }
};

class ObjectLayerPairFilterImpl final : public JPH::ObjectLayerPairFilter {
public:
    virtual bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override {
        if (inObject1 == Layers::NON_MOVING) return inObject2 == Layers::MOVING;
        return true;
    }
};


class mpJtContactListener : public JPH::ContactListener
{
public:
    std::unordered_map<JPH::BodyID, uint64_t> thatimaybeknowiuaebheuiwuiwub;
    mpJtContactListener() {}

    virtual void OnContactAdded(const JPH::Body &inBody1, const JPH::Body &inBody2, const JPH::ContactManifold &inManifold, JPH::ContactSettings &ioSettings) override
    {
        JPH::BodyID id1 = inBody1.GetID();
        JPH::BodyID id2 = inBody2.GetID();

        Instance* i1 = reinterpret_cast<Instance*>(inBody1.GetUserData());
        Instance* i2 = reinterpret_cast<Instance*>(inBody2.GetUserData());

        TriggerGameContactEvent(id1, id2, i1, i2, inManifold);
    }

virtual void OnContactRemoved(const JPH::SubShapeIDPair &inSubShapePair) override
    {
        JPH::BodyID bdid1 = inSubShapePair.GetBody1ID();
        JPH::BodyID bdid2 = inSubShapePair.GetBody2ID();

        uint64_t iid1 = 0;
        uint64_t iid2 = 0;
        bool found1 = false;
        bool found2 = false;

        {
            std::lock_guard<std::mutex> lock(queueMtx);

            auto it1 = thatimaybeknowiuaebheuiwuiwub.find(bdid1);
            if (it1 != thatimaybeknowiuaebheuiwuiwub.end()) {
                iid1 = it1->second;
                found1 = true;
                thatimaybeknowiuaebheuiwuiwub.erase(it1);
            }

            auto it2 = thatimaybeknowiuaebheuiwuiwub.find(bdid2);
            if (it2 != thatimaybeknowiuaebheuiwuiwub.end()) {
                iid2 = it2->second;
                found2 = true;
                thatimaybeknowiuaebheuiwuiwub.erase(it2);
            }
        }

        if (found1 && found2)
        {
            TriggerGameContactRemovedEvent(iid1, iid2);
        }
    }

    void handleQueues() {
        // Вызывается только после симуляции Jolt. Поэтому есть ли смысл использовать потокобезопасные методы?
        if (touchingQueue.empty() && unTouchingQueue.empty()) return;
        
        std::queue<PartTouchedInfo> localTouching;
        std::queue<std::pair<uint64_t, uint64_t>> localUnTouching;

        {
            std::lock_guard<std::mutex> lock(queueMtx);
            std::swap(touchingQueue, localTouching);
            std::swap(unTouchingQueue, localUnTouching);
        }

        

        while (!localTouching.empty()) {
            auto p = localTouching.front();

            BasePart* p1 = static_cast<BasePart*>(p.p1);
            BasePart* p2 = static_cast<BasePart*>(p.p2);

            
            p1->addTouched(p);

            auto reversed_p = p;
            reversed_p.p1 = p.p2;
            reversed_p.p2 = p.p1;
            reversed_p.in1 = p.in2;
            reversed_p.in2 = p.in1;

            reversed_p.worldSpaceNormal = p.worldSpaceNormal * -1;
            
            p2->addTouched(reversed_p);

            localTouching.pop();
        }
        while (!localUnTouching.empty()) {
            // Если один из объектов всё-таки был удалён, заместо него будет nullptr
            auto p = localUnTouching.front();

            BasePart* i1 = static_cast<BasePart*>(Instance::findInstanceByID(p.first));
            BasePart* i2 = static_cast<BasePart*>(Instance::findInstanceByID(p.second));


        // Даже если объекты уже и удалены
        // они будут просто помечены, как мертвые
        // следоватлеьно, просто исчезнут из памяти
        // минуя утечку
            if (i2) {
                if (i1) {
                    i2->removeTouched(i1);
                } else {
                    i2->removeDeadTouching(p.first);
                }
            }
            if (i1) {
                if (i2) {
                    i1->removeTouched(i2);
                } else {
                    i1->removeDeadTouching(p.second);
                }
            }

            localUnTouching.pop();
        }
    }

private:
    std::mutex queueMtx;
    std::queue<PartTouchedInfo> touchingQueue;
    std::queue<std::pair<uint64_t, uint64_t>> unTouchingQueue;

    void TriggerGameContactEvent(JPH::BodyID bdid1, JPH::BodyID bdid2, Instance* obj1, Instance* obj2, const JPH::ContactManifold &manifold) 
    {
        PartTouchedInfo p;
        p.p1 = obj1;
        p.p2 = obj2;

        
        size_t pointCount = manifold.mRelativeContactPointsOn1.size();
        p.in1.reserve(pointCount);
        p.in2.reserve(pointCount);

        for (size_t i = 0; i < pointCount; ++i)
        {
            JPH::Vec3 pt1 = manifold.GetWorldSpaceContactPointOn1(i);
            p.in1.push_back(Vec3{ pt1.GetX(), pt1.GetY(), pt1.GetZ() });

            JPH::Vec3 pt2 = manifold.GetWorldSpaceContactPointOn2(i);
            p.in2.push_back(Vec3{ pt2.GetX(), pt2.GetY(), pt2.GetZ() });
        }

        // Если по какой-то причине Jolt не вернул точки
        if (pointCount == 0) {
            p.in1.push_back(Vec3{0,0,0});
            p.in2.push_back(Vec3{0,0,0});
        }

        p.penetrationDepth = manifold.mPenetrationDepth;

        p.worldSpaceNormal = Vec3{
            manifold.mWorldSpaceNormal.GetX(),
            manifold.mWorldSpaceNormal.GetY(),
            manifold.mWorldSpaceNormal.GetZ()
        };

        {
            std::lock_guard<std::mutex> lock(queueMtx);
            touchingQueue.push(p);
            thatimaybeknowiuaebheuiwuiwub[bdid1] = obj1->InstanceID; // карочи лучше я запишу инстанс айди так как указатеиль может стать висячим а удаляяять мне лень я хочу сдохнуит
            thatimaybeknowiuaebheuiwuiwub[bdid2] = obj2->InstanceID;
        }
    }

    void TriggerGameContactRemovedEvent(uint64_t iid1, uint64_t iid2) 
    {
        std::lock_guard<std::mutex> lock(queueMtx);
        unTouchingQueue.push({iid1, iid2});
    }
};

class mpJtWorld {
    private:
        const JPH::uint cMaxBodies = 65536;
        const JPH::uint cMaxBodyPairs = 65536;
        const JPH::uint cMaxContactConstraints = 16384;
    public:
        JPH_OVERRIDE_NEW_DELETE

        Instance* whoami;

        std::unordered_map<Instance*, JPH::BodyID> BodyByInstance; 
        std::unordered_map<std::string, JPH::RefConst<JPH::Shape>> CollisionShapesByMipuAsset;
        std::unordered_map<std::string, JPH::RefConst<JPH::Shape>> MeshCollisionShapesByMipuAsset;
        
        // ИСПРАВЛЕНО: Используем JPH::Ref для автоматического управления жизненным циклом связей
        std::unordered_map<Instance*, JPH::Ref<JPH::FixedConstraint>> WeldByInstance;

        JPH::JobSystemThreadPool* JobSystem = nullptr;
        //JPH::JobSystemSingleThreaded* JobSystem = nullptr;
        JPH::TempAllocatorImpl* temp_allocator = nullptr;

        BPLayerInterfaceImpl* broad_phase_layer_interface = nullptr;
        ObjectVsBroadPhaseLayerFilterImpl* object_vs_broad_phase_layer_filter = nullptr;
        ObjectLayerPairFilterImpl* object_vs_object_layer_filter = nullptr;

        mpJtContactListener* mpjtcontact = nullptr;

        JPH::PhysicsSystem PhysicsSystem;

        mpJtWorld() {
            std::cout << "[System] Initalizing class: ";
            unsigned int cores = std::thread::hardware_concurrency();
            unsigned int num_threads = (cores > 1) ? (cores - 1) : 1;

            this->JobSystem = new JPH::JobSystemThreadPool(
                            JPH::cMaxPhysicsJobs,
                            JPH::cMaxPhysicsBarriers,
                            num_threads);
            //this->JobSystem = new JPH::JobSystemSingleThreaded(JPH::cMaxPhysicsJobs);

            std::cout << "1";
            this->temp_allocator = new JPH::TempAllocatorImpl(20 * 1024 * 1024);
            std::cout << "2";
            
            this->broad_phase_layer_interface = new BPLayerInterfaceImpl();
            this->object_vs_broad_phase_layer_filter = new ObjectVsBroadPhaseLayerFilterImpl();
            this->object_vs_object_layer_filter = new ObjectLayerPairFilterImpl();
            std::cout << "3";

            this->PhysicsSystem.Init(cMaxBodies, 0, cMaxBodyPairs, cMaxContactConstraints, 
                           *this->broad_phase_layer_interface, 
                           *this->object_vs_broad_phase_layer_filter, 
                           *this->object_vs_object_layer_filter);
            
            this->mpjtcontact = new mpJtContactListener();
            this->PhysicsSystem.SetContactListener(this->mpjtcontact);

            std::cout << "4" << std::endl;
        }

        bool mpHas(Instance* i) {
            return this->BodyByInstance.count(i) > 0 || this->WeldByInstance.count(i) > 0;
        }

        void mpSetGravity(Vec3 v) {
            PhysicsSystem.SetGravity(JPH::Vec3(v.x, v.y, v.z));
        }

        void updateBodyAllowedDOFs(JPH::BodyInterface& body_interface, JPH::BodyID bodyID, Vec3 af) {
            JPH::BodyLockWrite lock(PhysicsSystem.GetBodyLockInterface(), bodyID);
            if (lock.Succeeded() && lock.GetBody().GetMotionProperties()) {
                JPH::EAllowedDOFs allowed_dofs = JPH::EAllowedDOFs::All;
                if (af.x == 0.0f) allowed_dofs &= ~JPH::EAllowedDOFs::RotationX;
                if (af.y == 0.0f) allowed_dofs &= ~JPH::EAllowedDOFs::RotationY;
                if (af.z == 0.0f) allowed_dofs &= ~JPH::EAllowedDOFs::RotationZ;
        
                float mass = 1.0f / lock.GetBody().GetMotionProperties()->GetInverseMass();
                JPH::MassProperties mass_props = lock.GetBody().GetShape()->GetMassProperties();
                mass_props.ScaleToMass(mass);
        
                lock.GetBody().GetMotionProperties()->SetMassProperties(allowed_dofs, mass_props);
            }
        }

        void mpCreatePhysicsBody(Instance* part) {
            if (BodyByInstance.count(part)) return; // Защита от дубликатов

            Vec3 size = std::get<Vec3>(part->getCorrectlyProperty(PropertyID::Size));
            CFrame cf = std::get<CFrame>(part->getCorrectlyProperty(PropertyID::CFrame));
            float Mass = std::get<float>(part->getCorrectlyProperty(PropertyID::Mass));
            bool anchored = std::get<bool>(part->getCorrectlyProperty(PropertyID::Anchored));
            Vec3 vel = std::get<Vec3>(part->getCorrectlyProperty(PropertyID::Velocity));
            Vec3 rotvel = std::get<Vec3>(part->getCorrectlyProperty(PropertyID::RotVelocity));
            int PrimitiveType = std::get<int>(part->getCorrectlyProperty(PropertyID::Shape));
            Vec3 af = std::get<Vec3>(part->getCorrectlyProperty(PropertyID::AngularFactor));
            bool canCollide = std::get<bool>(part->getCorrectlyProperty(PropertyID::CanCollide));
            
            // Материал
            float Restitution = std::get<float>(part->getCorrectlyProperty(PropertyID::Restitution)); 
            float Friction = std::get<float>(part->getCorrectlyProperty(PropertyID::Friction)); 

            bool ForcePhysicsBodyToPrimitive = false;
            std::string meshAsset = "";
            
            if (part->isA("MeshPart")) {
                meshAsset = std::get<std::string>(part->getCorrectlyProperty(PropertyID::Asset));
                ForcePhysicsBodyToPrimitive = std::get<bool>(part->getCorrectlyProperty(PropertyID::ForcePhysicsBodyToPrimitive));
            }
            JPH::RefConst<JPH::Shape> shape = nullptr;

            if (!meshAsset.empty() && CollisionShapesByMipuAsset.count(meshAsset) && !ForcePhysicsBodyToPrimitive) {
                JPH::Vec3 scale(size.x / 2 / meters2my, size.y / 2 / meters2my, size.z / 2 / meters2my);
                shape = new JPH::ScaledShape(CollisionShapesByMipuAsset[meshAsset], scale);
            } else {
                shape = mpJtPrimitive(PrimitiveType, JPH::Vec3(
                    size.x / meters2my, size.y / meters2my, size.z / meters2my
                ));
            }

            bool isNotOwned = !part->local && (part->getOwner() != this->whoami);
            bool isStaticOrKinematic = anchored || isNotOwned;

            JPH::EMotionType motion_type = JPH::EMotionType::Dynamic;
            JPH::ObjectLayer object_layer = Layers::MOVING;

            if (isStaticOrKinematic) {
                motion_type = JPH::EMotionType::Kinematic;
            }
            if (anchored) {
                object_layer = Layers::NON_MOVING;
            }

            JPH::Vec3 position(cf.position.x / meters2my, cf.position.y / meters2my, cf.position.z / meters2my);
            /*JPH::Quat rotation = JPH::Quat::sEulerAngles(JPH::Vec3(
                cf.rotation.pitch * deg2rad, 
                cf.rotation.yaw   * deg2rad, 
                cf.rotation.roll  * deg2rad
            ));*/

            JPH::Quat rotation(cf.rotation.x, cf.rotation.y, cf.rotation.z, cf.rotation.w);


            JPH::BodyCreationSettings body_settings(shape, position, rotation, motion_type, object_layer);

            // CanCollide по-моему равнозначен с mIsSensor(но правда наоборот)
            // Но прочем тогда объект просто перестаёт принимать столкновения со всеми 
            body_settings.mIsSensor = !canCollide;

            if (!isStaticOrKinematic) {
                body_settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
                body_settings.mMassPropertiesOverride.mMass = Mass;
            }

            JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterface();
            JPH::Body* body = body_interface.CreateBody(body_settings);

            body->SetLinearVelocity(JPH::Vec3(vel.x, vel.y, vel.z));
            body->SetAngularVelocity(JPH::Vec3(rotvel.x, rotvel.y, rotvel.z));

            body->SetFriction(Restitution); 
            body->SetRestitution(Friction);

            updateBodyAllowedDOFs(body_interface, body->GetID(), af);

            body->SetUserData(reinterpret_cast<JPH::uint64>(part));
            BodyByInstance[part] = body->GetID();
            JPH::EActivation activation = isStaticOrKinematic ? JPH::EActivation::DontActivate : JPH::EActivation::Activate;
            body_interface.AddBody(body->GetID(), activation);
        }

        void mpOnOwnerOrAnchoredOrMassChanged(Instance* i) {
            auto it = BodyByInstance.find(i);
            if (it == BodyByInstance.end()) return;

            JPH::BodyID bodyID = it->second;
            JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterface();

            bool isAnchored = std::get<bool>(i->getCorrectlyProperty(PropertyID::Anchored));
            bool isExternalOwner = !i->local && (i->getOwner() != this->whoami);
            bool shouldBeStaticOrKinematic = isAnchored || isExternalOwner;

            JPH::EMotionType current_motion_type = body_interface.GetMotionType(bodyID);
            JPH::EMotionType target_motion_type = shouldBeStaticOrKinematic ? JPH::EMotionType::Kinematic : JPH::EMotionType::Dynamic;

            if (current_motion_type != target_motion_type) {
                JPH::ObjectLayer target_layer = isAnchored ? Layers::NON_MOVING : Layers::MOVING;
                body_interface.SetMotionType(bodyID, target_motion_type, JPH::EActivation::Activate);
                body_interface.SetObjectLayer(bodyID, target_layer);
            }

            if (target_motion_type == JPH::EMotionType::Dynamic) {
                float newMass = std::get<float>(i->getCorrectlyProperty(PropertyID::Mass));
        
                JPH::BodyLockWrite lock(PhysicsSystem.GetBodyLockInterface(), bodyID);
                if (lock.Succeeded() && lock.GetBody().GetMotionProperties()) {
                    JPH::MassProperties mass_properties;
                    mass_properties.mMass = newMass;
                
                    JPH::RefConst<JPH::Shape> current_shape = body_interface.GetShape(bodyID);
                    mass_properties.mInertia = current_shape->GetMassProperties().mInertia * (newMass / current_shape->GetMassProperties().mMass);

                    JPH::EAllowedDOFs dofs = lock.GetBody().GetMotionProperties()->GetAllowedDOFs();
                    lock.GetBody().GetMotionProperties()->SetMassProperties(dofs, mass_properties);
                }
                body_interface.ActivateBody(bodyID);
            }
        }

        void mpUpdateWeld(Instance* weld) {
            // ИСПРАВЛЕНО: Безопасное удаление старого констрейнта без двойного освобождения памяти
            if (WeldByInstance.count(weld)) {
                JPH::FixedConstraint* constraint = WeldByInstance[weld].GetPtr();
                if (constraint) {
                    PhysicsSystem.RemoveConstraint(constraint);
                }
                WeldByInstance.erase(weld);
            }

            Weld* w = static_cast<Weld*>(weld);
            BasePart* part0 = w->getPart0();
            BasePart* part1 = w->getPart1();

            if (part0 == nullptr || part1 == nullptr) return;
            if (!this->mpHas(part0) || !this->mpHas(part1)) return;

            JPH::BodyID idA = this->BodyByInstance[part0];
            JPH::BodyID idB = this->BodyByInstance[part1];

            JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterface();

            JPH::RVec3 posA = body_interface.GetPosition(idA);
            JPH::Quat rotA = body_interface.GetRotation(idA);
            JPH::RVec3 posB = body_interface.GetPosition(idB);

            JPH::FixedConstraintSettings settings;
            settings.mSpace = JPH::EConstraintSpace::WorldSpace;
            settings.mPoint1 = settings.mPoint2 = posB; 
            settings.mAxisX1 = settings.mAxisX2 = rotA.RotateAxisX();
            settings.mAxisY1 = settings.mAxisY2 = rotA.RotateAxisY();

            JPH::BodyLockWrite lockA(PhysicsSystem.GetBodyLockInterface(), idA);
            JPH::BodyLockWrite lockB(PhysicsSystem.GetBodyLockInterface(), idB);
    
            if (lockA.Succeeded() && lockB.Succeeded()) {
                JPH::FixedConstraint* fixed = static_cast<JPH::FixedConstraint*>(settings.Create(lockA.GetBody(), lockB.GetBody()));
                
                // ИСПРАВЛЕНО: JPH::Ref сам инкрементирует счетчик, AddRef() здесь не нужен!
                WeldByInstance[weld] = fixed; 
                PhysicsSystem.AddConstraint(fixed);
            }
        }

        void mpRefreshCollisionShape(Instance* part) {
            auto it = BodyByInstance.find(part);
            if (it == BodyByInstance.end()) return;

            JPH::BodyID bodyID = it->second;
            JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterface();

            Vec3 size = std::get<Vec3>(part->getCorrectlyProperty(PropertyID::Size));
            int PrimitiveType = std::get<int>(part->getCorrectlyProperty(PropertyID::Shape));
            bool ForcePhysicsBodyToPrimitive = false;

            std::string meshAsset = "";
            int CollisionShapeType = 0;
            if (part->isA("MeshPart")) {
                meshAsset = std::get<std::string>(part->getCorrectlyProperty(PropertyID::Asset));
                ForcePhysicsBodyToPrimitive = std::get<bool>(part->getCorrectlyProperty(PropertyID::ForcePhysicsBodyToPrimitive));
                CollisionShapeType = std::get<int>(part->getCorrectlyProperty(PropertyID::CollisionShapeType));
            }

            JPH::RefConst<JPH::Shape> newShape = nullptr;

            auto& Meshes = CollisionShapeType == 0 ? CollisionShapesByMipuAsset : MeshCollisionShapesByMipuAsset;

            if (
                !meshAsset.empty() && !ForcePhysicsBodyToPrimitive && (
                    Meshes.count(meshAsset)
                )
            ) {
                JPH::Vec3 scale(size.x / 2 / meters2my, size.y / 2 / meters2my, size.z / 2 / meters2my);
                newShape = new JPH::ScaledShape(Meshes[meshAsset], scale);
            } else {
                newShape = mpJtPrimitive(PrimitiveType, JPH::Vec3(
                    size.x / meters2my, size.y / meters2my, size.z / meters2my
                ));
            }

            body_interface.SetShape(bodyID, newShape, true, JPH::EActivation::Activate);
        }

        void mpOnPropertyChange(Instance* part, PropertyID key, const std::string& calledby) {
            if (calledby == "phystick") return;

            auto it = BodyByInstance.find(part);
            if (it == BodyByInstance.end()) return;

            JPH::BodyID bodyID = it->second;
            JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterface();

            if (key == PropertyID::CFrame) {
                CFrame cf = std::get<CFrame>(part->getCorrectlyProperty(key));
        
                JPH::Vec3 position(cf.position.x / meters2my, cf.position.y / meters2my, cf.position.z / meters2my);
                /*JPH::Quat rotation = JPH::Quat::sEulerAngles(JPH::Vec3(
                    cf.rotation.pitch * deg2rad, 
                    cf.rotation.yaw   * deg2rad, 
                    cf.rotation.roll  * deg2rad
                ));*/
                JPH::Quat rotation(cf.rotation.x, cf.rotation.y, cf.rotation.z, cf.rotation.w);

                body_interface.SetPositionAndRotation(bodyID, position, rotation, JPH::EActivation::Activate);
            }
    
            if (
                    key == PropertyID::Size ||
                    key == PropertyID::Asset ||
                    key == PropertyID::ForcePhysicsBodyToPrimitive ||
                    key == PropertyID::Shape ||
                    key == PropertyID::CollisionShapeType
            ) {
                this->mpRefreshCollisionShape(part);
            }

            if (key == PropertyID::CanCollide) {
                bool f = std::get<bool>(part->getCorrectlyProperty(PropertyID::CanCollide));
                JPH::BodyLockWrite lock(PhysicsSystem.GetBodyLockInterface(), bodyID);
    
                if (lock.Succeeded()) {
                    JPH::Body &body = lock.GetBody();
                    body.SetIsSensor(!f); 
                }
            }

            if (key == PropertyID::Friction) {
                float f = std::get<float>(part->getCorrectlyProperty(PropertyID::Friction));
                body_interface.SetFriction(bodyID, f);
            }

            if (key == PropertyID::Restitution) {
                float r = std::get<float>(part->getCorrectlyProperty(PropertyID::Restitution));
                body_interface.SetRestitution(bodyID, r);
            }
    
            if (key == PropertyID::AngularFactor) {
                Vec3 af = std::get<Vec3>(part->getCorrectlyProperty(PropertyID::AngularFactor));
                updateBodyAllowedDOFs(body_interface, bodyID, af);
            }

            if (key == PropertyID::Velocity) {
                Vec3 vel = std::get<Vec3>(part->getCorrectlyProperty(key));
                body_interface.SetLinearVelocity(bodyID, JPH::Vec3(vel.x, vel.y, vel.z));
            }
    
            if (key == PropertyID::RotVelocity) {
                Vec3 rotvel = std::get<Vec3>(part->getCorrectlyProperty(key));
                body_interface.SetAngularVelocity(bodyID, JPH::Vec3(rotvel.x, rotvel.y, rotvel.z));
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
                        auto mdl = _loadGLBFromBytes(asset->data);
                    
                        if (mdl.has_value()) {
                            CollisionShapesByMipuAsset[name] = createCollisionConvexHullShapeFromGltfBuffer(mdl.value());
                            MeshCollisionShapesByMipuAsset[name] = createCollisionMeshShapeFromGltfBuffer(mdl.value());
                        }

                        for (auto const& [part, bodyID] : BodyByInstance) {
                            if (part->isA("MeshPart")) {
                                std::string currentAsset = std::get<std::string>(part->getCorrectlyProperty(PropertyID::Asset));
                                if (currentAsset == name) {
                                    mpRefreshCollisionShape(part);
                                }
                            }
                        }
                    } catch(const std::exception& err) {
                        std::cout << "[System] Cannot import :< (" << err.what() << ")" << std::endl;
                        return;
                    }
                }
            } else {
                if (asset->type == AssetType::Mesh) {
                    if (CollisionShapesByMipuAsset.count(name) || MeshCollisionShapesByMipuAsset.count(name)) {
                        for (auto const& [part, bodyID] : BodyByInstance) {
                            if (part->isA("MeshPart")) {
                                std::string currentAsset = std::get<std::string>(part->getCorrectlyProperty(PropertyID::Asset));
                                if (currentAsset == name) {
                                    mpRefreshCollisionShape(part);
                                }
                            }
                        }
                        CollisionShapesByMipuAsset.erase(name);
                        MeshCollisionShapesByMipuAsset.erase(name);
                    }
                }
            }
        }

        void mpRemoveInstance(Instance* part) {
            if (part->isA("BasePart") && BodyByInstance.count(part)) {
                JPH::BodyID bodyID = BodyByInstance[part];
                BodyByInstance.erase(part);

                JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterface();
                body_interface.RemoveBody(bodyID);
                body_interface.DestroyBody(bodyID);
            }
    
            if (part->isA("Weld") && WeldByInstance.count(part)) {
                // ИСПРАВЛЕНО: Безопасное извлечение и удаление без ручного Release
                JPH::FixedConstraint* constraint = WeldByInstance[part].GetPtr();
                WeldByInstance.erase(part);
                if (constraint) {
                    PhysicsSystem.RemoveConstraint(constraint);
                }
            }
        }

        void mpUpdate() {
            JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterface();

            for (auto const& [part, bodyID] : BodyByInstance) {
                if (part->getOwner() != whoami && !part->local) continue;
                if (!body_interface.IsActive(bodyID)) continue;

                JPH::RVec3 position;
                JPH::Quat rotation;
                body_interface.GetPositionAndRotation(bodyID, position, rotation);

                CFrame newCf;
                newCf.position = { 
                    position.GetX() * meters2my,
                    position.GetY() * meters2my,
                    position.GetZ() * meters2my
                };

                /*JPH::Vec3 euler = rotation.GetEulerAngles();
                newCf.rotation = {
                    euler.GetX() * rad2deg, 
                    euler.GetY() * rad2deg, 
                    euler.GetZ() * rad2deg  
                };*/
                newCf.rotation = {
                    rotation.GetX(),
                    rotation.GetY(),
                    rotation.GetZ(),
                    rotation.GetW()
                };

                part->setProperty(PropertyID::CFrame, newCf, true, false, "phystick");

                JPH::Vec3 vel = body_interface.GetLinearVelocity(bodyID);
                part->setProperty(PropertyID::Velocity, Vec3{vel.GetX() * meters2my, vel.GetY() * meters2my, vel.GetZ() * meters2my}, true, false, "phystick");

                JPH::Vec3 rotvel = body_interface.GetAngularVelocity(bodyID);
                part->setProperty(PropertyID::RotVelocity, Vec3{rotvel.GetX() * meters2my, rotvel.GetY() * meters2my, rotvel.GetZ() * meters2my}, true, false, "phystick");
            }

            this->mpjtcontact->handleQueues();
        }

        void applyImpulseToBody(Instance* part, Vec3 p) {
            auto it = BodyByInstance.find(part);
            if (it == BodyByInstance.end()) return;

            JPH::BodyID bodyID = it->second;
    
            JPH::BodyInterface& body_interface = PhysicsSystem.GetBodyInterfaceNoLock();

            if (body_interface.GetMotionType(bodyID) != JPH::EMotionType::Dynamic) {
                return; 
            }
    
            JPH::Vec3 currentVel = body_interface.GetLinearVelocity(bodyID);

            float dx = p.x - currentVel.GetX();
            float dz = p.z - currentVel.GetZ();
            float dy = 0.0f;
            if (p.y > 0.001f) {
                dy = p.y - currentVel.GetY(); 
            }

            float mass = 1.0f;
    
            const JPH::Body* body = PhysicsSystem.GetBodyLockInterfaceNoLock().TryGetBody(bodyID);
            if (body && body->GetMotionProperties()) {
                float invMass = body->GetMotionProperties()->GetInverseMass();
                if (invMass > 0.0f) {
                    mass = 1.0f / invMass;
                }
            }

            JPH::Vec3 impulse(
                dx * mass * 0.25f,
                dy * mass,
                dz * mass * 0.25f
            );

            body_interface.AddImpulse(bodyID, impulse);

            if (p.x != 0 || p.y != 0 || p.z != 0) {
                body_interface.ActivateBody(bodyID);
            }
        }

        void mpSimulationAndUpdate(float dt) {
            PhysicsSystem.Update(dt, 1, temp_allocator, JobSystem);
            this->mpUpdate();
        }

        ~mpJtWorld() {
            // ИСПРАВЛЕНО: Безопасный порядок удаления: сначала убираем констрейнты и тела
            for (auto it = WeldByInstance.begin(); it != WeldByInstance.end(); ) {
                Instance* part = it->first;
                ++it;
                mpRemoveInstance(part);
            }

            for (auto it = BodyByInstance.begin(); it != BodyByInstance.end(); ) {
                Instance* part = it->first;
                ++it;
                mpRemoveInstance(part);
            }

            WeldByInstance.clear();
            BodyByInstance.clear();
            CollisionShapesByMipuAsset.clear();
            MeshCollisionShapesByMipuAsset.clear();

            delete JobSystem;
            delete temp_allocator;

            delete broad_phase_layer_interface;
            delete object_vs_broad_phase_layer_filter;
            delete object_vs_object_layer_filter;
        }
};