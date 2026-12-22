#pragma once

#include "GLMSerialization.h"
#include "JoltSerialization.h"

#include "transform.h"
#include "info.h"
#include "camera.h"
#include "collider.h"
#include "mesh.h"
#include "rigidbody.h"
#include "script.h"
#include "shader.h"
#include "material.h"
#include "PhysicsSystem.h"
#include <stdexcept>


inline void to_json(json& j, const Transform& t) {
  j = {{"position", t.position}, {"rotation", t.rotation},
       {"rotationQ", t.rotationQ}, {"scale", t.scale}};
}

inline void from_json(const json& j, Transform& t) {
  j.at("position").get_to(t.position);
  j.at("rotation").get_to(t.rotation);
  j.at("scale").get_to(t.scale);
  if (j.contains("rotationQ")) j.at("rotationQ").get_to(t.rotationQ);
  else t.rotationQ = glm::quat(glm::radians(t.rotation));
}

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
	Info,
	name
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
  Camera,
  front,
  up,
  right,
  world_up,
  yaw,
  pitch,
  movement_speed,
  mouse_sensitivity,
  zoom
)

NLOHMANN_JSON_SERIALIZE_ENUM(ColliderType, {
	{static_cast<ColliderType>(-1), nullptr},
	{ColliderType::Box, "Box"},
	{ColliderType::Sphere, "Sphere"},
	{ColliderType::Capsule, "Capsule"}
})

inline void to_json(json& j, const Collider& collider) {
  const Collider c = PhysicsSystem::getColliderSettings(collider);
  j = {{"type", c.type}, {"halfExtents", c.halfExtents}, {"radius", c.radius},
       {"halfHeight", c.halfHeight}, {"convexRadius", c.convexRadius}, {"trigger", c.trigger}};
}

inline void from_json(const json& j, Collider& c) {
  j.at("type").get_to(c.type);
  j.at("halfExtents").get_to(c.halfExtents);
  j.at("radius").get_to(c.radius);
  j.at("halfHeight").get_to(c.halfHeight);
  c.convexRadius = j.value("convexRadius", JPH::cDefaultConvexRadius);
  j.at("trigger").get_to(c.trigger);
}

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RigidBody, motionType, mass, friction, restitution)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Script, lua_file)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Vertex, pos, normal, uv)
inline void to_json(json& j, const Material& material) {
  j = {{"color", material.color}, {"texturePath", material.texturePath},
       {"tiling", material.tiling}, {"emission", material.emission}};
}

inline void from_json(const json& j, Material& material) {
  j.at("color").get_to(material.color);
  material.texturePath = j.value("texturePath", std::string{});
  material.tiling = j.value("tiling", glm::vec2(1.0f));
  material.emission = j.value("emission", 0.0f);
}
inline void to_json(json& j, const Mesh& mesh) {
  j = {{"is_imported", mesh.is_imported}, {"sourcePath", mesh.sourcePath}, {"vertices", mesh.vertices}, {"indices", mesh.indices}};
}

inline void from_json(const json& j, Mesh& mesh) {
  j.at("is_imported").get_to(mesh.is_imported);
  mesh.sourcePath = j.value("sourcePath", std::string{});
  j.at("vertices").get_to(mesh.vertices);
  j.at("indices").get_to(mesh.indices);
  mesh.index_count = static_cast<unsigned int>(mesh.indices.size());
}

inline void to_json(json& j, const Shader& s) {
  j = {{"vertexPath", s.shaderObj ? s.shaderObj->vertexPath : s.vertexPath},
       {"fragmentPath", s.shaderObj ? s.shaderObj->fragmentPath : s.fragmentPath}};
}

inline void from_json(const json& j, Shader& s) {
  j.at("vertexPath").get_to(s.vertexPath);
  j.at("fragmentPath").get_to(s.fragmentPath);
}
