#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <glm/glm.hpp>

enum class ColliderType {
    Box,
    Sphere,
    Capsule
};

struct Collider {
    ColliderType type = ColliderType::Box;

    glm::vec3 halfExtents{0.5f};
    float radius = 0.5f;
    float halfHeight = 0.5f;
    float convexRadius = JPH::cDefaultConvexRadius;

    JPH::RefConst<JPH::Shape> shape;

    bool trigger = false;
};
