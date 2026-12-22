#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyInterface.h>

#include <memory>

#include "registry.h"
#include "collider.h"
#include "rigidbody.h"
#include "transform.h"

class PhysicsSystem {
public:
    PhysicsSystem();
    ~PhysicsSystem();

    PhysicsSystem(const PhysicsSystem&) = delete;
    PhysicsSystem& operator=(const PhysicsSystem&) = delete;

    JPH::BodyInterface& getBodyInterface();
    
    void init();

    void createBody(Registry& registry, Entity entity);
    void createShape(Registry& registry, Entity entity);
    void removeBody(Registry& registry, Entity entity);

    static Collider getColliderSettings(const Collider& collider);
    void setTransform(Registry& registry, Entity entity, const Transform& transform);
    void setCollider(Registry& registry, Entity entity, Collider collider);
    void setRigidBody(Registry& registry, Entity entity, RigidBody rigidBody);

    void setPaused(bool paused);

    void update(Registry& registry, float deltaTime);

    void shutdown(Registry& registry);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;

    float accumulator = 0.0f;
    bool paused = false;

    void createShape(Collider& collider);
    void createBody(Entity entity, const Transform& transform, Collider& collider, RigidBody& rigidBody);
    void replaceBody(Registry& registry, Entity entity, Collider& collider, RigidBody rigidBody);
};
